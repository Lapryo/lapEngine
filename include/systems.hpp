#pragma once

#include <lap/config.hpp>

namespace lapCore::SYSTEMS
{
}

#if LAP_INCLUDE_RENDER_SYSTEM
#include "systems/render_sys.hpp"
#endif
#if LAP_INCLUDE_PHYSICS_SYSTEM
#include "systems/physics_sys.hpp"
#endif
#if LAP_INCLUDE_SOUND_SYSTEM
#include "systems/sound_sys.hpp"
#endif
#if LAP_INCLUDE_GUI_SYSTEM
#include "systems/gui_sys.hpp"
#endif
#if LAP_INCLUDE_INPUT_SYSTEM
#include "systems/input_sys.hpp"
#endif
#if LAP_INCLUDE_SCRIPT_SYSTEM
#include "systems/script_sys.hpp"
#endif
