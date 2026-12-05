#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_PHYSICS_SYSTEM

#include "box2d/box2d.h"
#include "system.hpp"
#include <unordered_map>

namespace lapCore::SYSTEMS
{
    class PhysicsSystem : public System
    {
    public:
        ~PhysicsSystem();
        PhysicsSystem(Scene* scene, unsigned int order) : System(order, scene)
        {
            // Create the physics world
            b2WorldDef worldDef = b2DefaultWorldDef();
            worldID = b2CreateWorld(&worldDef);

            RegisterBodies();
        }

        void
        Update(float deltaTime) override;

        void
        RegisterBodies();
        b2BodyId
        Create2DBody(b2BodyDef bodyDef, b2ShapeDef shapeDef, b2Polygon polygon);

        b2WorldId worldID;
        std::unordered_map<Object, b2BodyId> bodyMap;

        // Each retained scene advances its own physics timeline.
        float accumulator = 0.f;

        std::string
        GetName() const override
        {
            return "physics";
        }
    };
} // namespace lapCore::SYSTEMS

#endif
