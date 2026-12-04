#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_INPUT_SYSTEM

#include "system.hpp"
#include "actionmap.hpp"

namespace lapCore::SYSTEMS
{
    class InputSystem : public System
    {
    public:
        InputSystem(Scene* scene, unsigned int order) : System(order, scene) {}

        void
        Update(float deltaTime) override;

        std::vector<int> consumedKeys;
        std::vector<int> consumedMouseButtons;
        std::vector<int> consumedGamepadButtons;
        std::vector<int> consumedGamepadAxes;

        std::string
        GetName() const override
        {
            return "input";
        }

    private:
        bool
        HandleKeyboardInput(ActionMap::InputEntry& entry, int key);
        bool
        HandleMouseInput(ActionMap::InputEntry& entry, int button);
        bool
        HandleGamepadInput(ActionMap::InputEntry& entry,
                           ActionMap::ControlType controlType, int button,
                           int gamepad);
    };
} // namespace lapCore::SYSTEMS

#endif
