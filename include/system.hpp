#pragma once

#include "types.hpp"

#include <entt/entt.hpp>
#include <string>

namespace lapCore
{
    struct Scene;

    class System
    {
    public:
        System(unsigned int order, Scene* scene) : order(order), scene(scene) {}
        virtual ~System() = default;
        virtual void
        Update(float deltaTime) = 0;
        virtual std::string
        GetName() const = 0;
        virtual void
        Disconnect()
        {
        } // Remove EnTT callbacks before teardown.

        unsigned int order;
        bool active = true;
        Scene* scene;
    };
} // namespace lapCore
