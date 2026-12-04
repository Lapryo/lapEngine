#include "project/registration.hpp"

#include "project/project.hpp"

#include "json/structs.hpp"
#include "elements.hpp"

void
lapCore::RegisterElements()
{
    // JSON
#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
    Middleman::Register<ELEMENTS::Transform2D>("transform-2d");
#endif
#if LAP_INCLUDE_ELEMENT_PHYSICS2D
    Middleman::Register<ELEMENTS::Physics2D>("physics-2d");
#endif
#if LAP_INCLUDE_ELEMENT_SOUND_POINT
    Middleman::Register<ELEMENTS::SoundPoint>("sound-point");
#endif
#if LAP_INCLUDE_ELEMENT_UIFRAME
    Middleman::Register<ELEMENTS::UIFrame>("ui-frame");
#endif
#if LAP_INCLUDE_ELEMENT_UILIST
    Middleman::Register<ELEMENTS::UIList>("ui-list");
#endif
#if LAP_INCLUDE_ELEMENT_UIGRADIENT
    Middleman::Register<ELEMENTS::UIGradient>("ui-gradient");
#endif
    // Middleman::Register<ELEMENTS::UIGrid>("ui-grid");
#if LAP_INCLUDE_ELEMENT_SPRITE
    Middleman::Register<ELEMENTS::Sprite>("sprite");
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
    Middleman::Register<ELEMENTS::UIImage>("ui-image");
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
    Middleman::Register<ELEMENTS::UITextLabel>("ui-text-label");
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    Middleman::Register<ELEMENTS::UIButton>("ui-button");
#endif
#if LAP_INCLUDE_ELEMENT_TAG
    Middleman::Register<ELEMENTS::Tags>("tags");
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    Middleman::Register<ELEMENTS::Parameter>("parameter");
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    Middleman::Register<ELEMENTS::Parameters>("parameters");
#endif
#if LAP_INCLUDE_ELEMENT_SCRIPT
    Middleman::Register<ELEMENTS::Script>("script");
#endif

#if LAP_INCLUDE_YAML
    // YAML
#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
    Middleman::Register<ELEMENTS::Transform2D, fkyaml::node>("transform-2d");
#endif
#if LAP_INCLUDE_ELEMENT_PHYSICS2D
    Middleman::Register<ELEMENTS::Physics2D, fkyaml::node>("physics-2d");
#endif
#if LAP_INCLUDE_ELEMENT_SOUND_POINT
    Middleman::Register<ELEMENTS::SoundPoint, fkyaml::node>("sound-point");
#endif
#if LAP_INCLUDE_ELEMENT_UIFRAME
    Middleman::Register<ELEMENTS::UIFrame, fkyaml::node>("ui-frame");
#endif
#if LAP_INCLUDE_ELEMENT_UILIST
    Middleman::Register<ELEMENTS::UIList, fkyaml::node>("ui-list");
#endif
#if LAP_INCLUDE_ELEMENT_UIGRADIENT
    Middleman::Register<ELEMENTS::UIGradient, fkyaml::node>("ui-gradient");
#endif
    // Middleman::Register<ELEMENTS::UIGrid, fkyaml::node>("ui-grid");
#if LAP_INCLUDE_ELEMENT_SPRITE
    Middleman::Register<ELEMENTS::Sprite, fkyaml::node>("sprite");
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
    Middleman::Register<ELEMENTS::UIImage, fkyaml::node>("ui-image");
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
    Middleman::Register<ELEMENTS::UITextLabel, fkyaml::node>("ui-text-label");
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    Middleman::Register<ELEMENTS::UIButton, fkyaml::node>("ui-button");
#endif
#if LAP_INCLUDE_ELEMENT_TAG
    Middleman::Register<ELEMENTS::Tags, fkyaml::node>("tags");
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    Middleman::Register<ELEMENTS::Parameter, fkyaml::node>("parameter");
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    Middleman::Register<ELEMENTS::Parameters, fkyaml::node>("parameters");
#endif
#if LAP_INCLUDE_ELEMENT_SCRIPT
    Middleman::Register<ELEMENTS::Script, fkyaml::node>("script");
#endif
#endif
}
