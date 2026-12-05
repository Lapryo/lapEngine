#include "project/registration.hpp"

#include "project/project.hpp"

#include "json/structs.hpp"
#include "eutil.hpp"

void
lapCore::RegisterEUTIL()
{
    // JSON
    Middleman::Register<ETYPES::HorizontalAlignment>("horizontal-alignment");
    Middleman::Register<ETYPES::VerticalAlignment>("vertical-alignment");
    Middleman::Register<ETYPES::Alignment>("alignment");
    Middleman::Register<ETYPES::Renderable>("renderable");
    Middleman::Register<ETYPES::Axis2D>("axis-2d");
    Middleman::Register<ETYPES::ScrollSettings>("scroll-settings");
    Middleman::Register<ETYPES::Animated>("animated");
    Middleman::Register<ETYPES::Direction2D>("direction-2d");
    Middleman::Register<ETYPES::FrameVector>("frame-vector");
    Middleman::Register<ETYPES::Padding>("padding");
    Middleman::Register<ETYPES::UITransform>("ui-transform");
}
