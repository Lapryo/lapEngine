#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_SOUND_SYSTEM

#include "system.hpp"

namespace lapCore::SYSTEMS
{
    class SoundSystem : public System
    {
    public:
        SoundSystem(Scene* scene, unsigned int order) : System(order, scene) {}

        void
        Update(float deltaTime) override;

        std::string
        GetName() const override
        {
            return "sound";
        }
    };
} // namespace lapCore::SYSTEMS

#endif
