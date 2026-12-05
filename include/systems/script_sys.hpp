#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_SCRIPT_SYSTEM

#include "system.hpp"

namespace lapCore::SYSTEMS
{
    class ScriptSystem : public System
    {
    public:
        ScriptSystem(Scene* scene, unsigned int order) : System(order, scene) {}

        void
        Update(float deltaTime) override;

        void
        OnDestroy();
        void Disconnect() override { OnDestroy(); }
        void OnDestroyObject(Object object);

        std::string
        GetName() const override
        {
            return "script";
        }
    };
} // namespace lapCore::SYSTEMS

#endif
