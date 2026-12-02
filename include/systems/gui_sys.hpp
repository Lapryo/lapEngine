#pragma once

#include "system.hpp"

namespace lapCore::SYSTEMS
{
    class GUISystem : public System
    {
    public:
        GUISystem(Scene* scene, unsigned int order) : System(order, scene) {}

        void
        Update(float deltaTime, entt::registry& registry) override;

        void
        ResetInUIList();

        void
        MarkUIDirty(Scene* scene, entt::registry& registry, entt::entity entity);

        void
        Connect(entt::registry& registry);
        void
        Disconnect(entt::registry& registry) override;
        void
        OnUIUpdated(entt::registry& registry, Object entity);

        std::string
        GetName() const override
        {
            return "gui";
        }
    };
}