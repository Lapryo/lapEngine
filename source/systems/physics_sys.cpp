#include "systems/physics_sys.hpp"
#include "scene.hpp"
#include "elements.hpp"
#include <cmath>
#include <algorithm>

namespace lapCore::SYSTEMS
{
    PhysicsSystem::~PhysicsSystem()
    {
        Disconnect();
        b2DestroyWorld(worldID);
    }

    void PhysicsSystem::Connect()
    {
        if (connected) return;
        scene->objects.on_destroy<ELEMENTS::Physics2D>()
            .connect<&PhysicsSystem::RemoveBody>(*this);
        connected = true;
    }

    void PhysicsSystem::Disconnect()
    {
        if (!connected) return;
        scene->objects.on_destroy<ELEMENTS::Physics2D>()
            .disconnect<&PhysicsSystem::RemoveBody>(*this);
        connected = false;
    }

    void PhysicsSystem::RemoveBody(entt::registry&, Object entity)
    {
        auto it = bodyMap.find(entity);
        if (it == bodyMap.end()) return;
        if (b2Body_IsValid(it->second)) b2DestroyBody(it->second);
        bodyMap.erase(it);
    }

    void
    PhysicsSystem::RegisterBodies()
    {
        for (auto it = bodyMap.begin(); it != bodyMap.end();) {
            if (!scene->objects.valid(it->first) || !scene->objects.all_of<ELEMENTS::Physics2D>(it->first)) {
                if (b2Body_IsValid(it->second)) b2DestroyBody(it->second);
                it = bodyMap.erase(it);
            } else ++it;
        }
        auto view = scene->objects.view<ELEMENTS::Physics2D>();
        for (auto [e, physics] : view.each())
        {
            if (!b2Body_IsValid(bodyMap[e]))
                bodyMap[e] = Create2DBody(physics.bodyDef, physics.shapeDef,
                                          physics.polygon);
        }
    }

    b2BodyId
    PhysicsSystem::Create2DBody(b2BodyDef bodyDef, b2ShapeDef shapeDef,
                                b2Polygon polygon)
    {
        b2BodyId bodyId = b2CreateBody(worldID, &bodyDef);
        b2CreatePolygonShape(bodyId, &shapeDef, &polygon);
        return bodyId;
    }

    const float timeStep = 1.f / 60.f;

    void
    PhysicsSystem::Update(float deltaTime)
    {
        RegisterBodies();
        if (!std::isfinite(deltaTime) || deltaTime < 0.f) return;
        accumulator = std::min(accumulator + deltaTime, timeStep * 8.f);
        while (accumulator >= timeStep)
        {
            b2World_Step(worldID, timeStep, 4);
            accumulator -= timeStep;
        }

        auto view =
            scene->objects.view<ELEMENTS::Transform2D, ELEMENTS::Physics2D>();
        for (auto [entity, origin, physics] : view.each())
        {
            if (b2Body_IsValid(bodyMap[entity]))
            {
                auto bodyPos = b2Body_GetPosition(bodyMap[entity]);
                origin.position = {bodyPos.x, bodyPos.y};
                b2Rot rotation = b2Body_GetRotation(bodyMap[entity]);
                float radians = atan2f(rotation.s, rotation.c);
                float degrees = radians * RAD2DEG;
                if (degrees < 0)
                    degrees += 360.0f;
                origin.rotation = degrees;
            }
        }
    }
} // namespace lapCore::SYSTEMS
