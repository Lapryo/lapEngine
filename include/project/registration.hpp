#pragma once
#include <lap/config.hpp>

namespace lapCore
{
    void
    RegisterEUTIL();
    void
    RegisterElements();
    void
    RegisterRaylib();
#if LAP_USE_BOX2D
    void
    RegisterBox2D();
#endif
} // namespace lapCore
