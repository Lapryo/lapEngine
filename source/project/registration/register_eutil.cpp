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
    Middleman::reverseLookup["frame-std::vector"] = GetTypeID<ETYPES::FrameVector>();
    Middleman::Register<ETYPES::Padding>("padding");
    Middleman::Register<ETYPES::UITransform>("ui-transform");

#if LAP_INCLUDE_YAML
    // YAML
    Middleman::Register<ETYPES::HorizontalAlignment, fkyaml::node>(
        "horizontal-alignment");
    Middleman::Register<ETYPES::VerticalAlignment, fkyaml::node>(
        "vertical-alignment");
    Middleman::Register<ETYPES::Alignment, fkyaml::node>("alignment");
    Middleman::Register<ETYPES::Renderable, fkyaml::node>("renderable");
    Middleman::Register<ETYPES::Axis2D, fkyaml::node>("axis-2d");
    Middleman::Register<ETYPES::ScrollSettings, fkyaml::node>("scroll-settings");
    Middleman::Register<ETYPES::Animated, fkyaml::node>("animated");
    Middleman::Register<ETYPES::Direction2D, fkyaml::node>("direction-2d");
    Middleman::Register<ETYPES::FrameVector, fkyaml::node>("frame-vector");
    Middleman::Register<ETYPES::Padding, fkyaml::node>("padding");
    Middleman::Register<ETYPES::UITransform, fkyaml::node>("ui-transform");
#endif
}
