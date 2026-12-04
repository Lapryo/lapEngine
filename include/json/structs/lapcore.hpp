#pragma once

#include "middleman.hpp"

#include "project/project.hpp"
#include "elements.hpp"

namespace lapCore::mmJSON
{
    // ETYPES
    using json = nlohmann::json;

    template <> struct Serializer<ETYPES::Renderable>
    {
        static json
        to_json(const ETYPES::Renderable& r, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Renderable& r, const json& j);
    };

    template <> struct Serializer<ETYPES::Axis2D>
    {
        static json
        to_json(const ETYPES::Axis2D& a, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Axis2D& a, const json& j);
    };

    template <> struct Serializer<ETYPES::ScrollSettings>
    {
        static json
        to_json(const ETYPES::ScrollSettings& s,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::ScrollSettings& s, const json& j);
    };

    template <> struct Serializer<ETYPES::Animated>
    {
        static json
        to_json(const ETYPES::Animated& a, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Animated& a, const json& j);
    };

    template <> struct Serializer<ETYPES::HorizontalAlignment>
    {
        static json
        to_json(const ETYPES::HorizontalAlignment& h,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::HorizontalAlignment& h, const json& j);
    };

    template <> struct Serializer<ETYPES::VerticalAlignment>
    {
        static json
        to_json(const ETYPES::VerticalAlignment& v,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::VerticalAlignment& v, const json& j);
    };

    template <> struct Serializer<ETYPES::Direction2D>
    {
        static json
        to_json(const ETYPES::Direction2D& d, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Direction2D& d, const json& j);
    };

    template <> struct Serializer<ETYPES::Alignment>
    {
        static json
        to_json(const ETYPES::Alignment& a, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Alignment& a, const json& j);
    };

    template <> struct Serializer<ETYPES::FrameVector>
    {
        static json
        to_json(const ETYPES::FrameVector& v, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::FrameVector& v, const json& j);
    };

    template <> struct Serializer<ETYPES::Padding>
    {
        static json
        to_json(const ETYPES::Padding& p, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::Padding& p, const json& j);
    };

    template <> struct Serializer<ETYPES::UITransform>
    {
        static json
        to_json(const ETYPES::UITransform& t, SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::UITransform& t, const json& j);
    };

    // ELEMENTS

#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
    template <> struct Serializer<ELEMENTS::Transform2D>
    {
        static json
        to_json(const ELEMENTS::Transform2D& t,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Transform2D& t, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_PHYSICS2D
    template <> struct Serializer<ELEMENTS::Physics2D>
    {
        static json
        to_json(const ELEMENTS::Physics2D& p, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Physics2D& p, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_SOUND_POINT
    template <> struct Serializer<ELEMENTS::SoundPoint>
    {
        static json
        to_json(const ELEMENTS::SoundPoint& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::SoundPoint& s, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UIFRAME
    template <> struct Serializer<ELEMENTS::UIFrame>
    {
        static json
        to_json(const ELEMENTS::UIFrame& f, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIFrame& f, const json& j);
    };
#endif

    template <> struct Serializer<ETYPES::UIListSpreading>
    {
        static json
        to_json(const ETYPES::UIListSpreading& s,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ETYPES::UIListSpreading& s, const json& j);
    };

#if LAP_INCLUDE_ELEMENT_UILIST
    template <> struct Serializer<ELEMENTS::UIList>
    {
        static json
        to_json(const ELEMENTS::UIList& l, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIList& l, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UIGRADIENT
    template <> struct Serializer<ELEMENTS::UIGradient>
    {
        static json
        to_json(const ELEMENTS::UIGradient& g, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIGradient& g, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_SPRITE
    template <> struct Serializer<ELEMENTS::Sprite>
    {
        static json
        to_json(const ELEMENTS::Sprite& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Sprite& s, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UIIMAGE
    template <> struct Serializer<ELEMENTS::UIImage>
    {
        static json
        to_json(const ELEMENTS::UIImage& i, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIImage& i, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
    template <> struct Serializer<ELEMENTS::UITextLabel>
    {
        static json
        to_json(const ELEMENTS::UITextLabel& l,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UITextLabel& l, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UIBUTTON
    template <> struct Serializer<ELEMENTS::UIButtonEventCallbacks>
    {
        static json
        to_json(const ELEMENTS::UIButtonEventCallbacks& c,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIButtonEventCallbacks& c, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_UIBUTTON
    template <> struct Serializer<ELEMENTS::UIButton>
    {
        static json
        to_json(const ELEMENTS::UIButton& b, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIButton& b, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_TAG
    template <> struct Serializer<ELEMENTS::Tags>
    {
        static json
        to_json(const ELEMENTS::Tags& t, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Tags& t, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_PARAMETER
    template <> struct Serializer<ELEMENTS::Parameter>
    {
        static json
        to_json(const ELEMENTS::Parameter& param,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Parameter& param, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_PARAMETER
    template <> struct Serializer<ELEMENTS::Parameters>
    {
        static json
        to_json(const ELEMENTS::Parameters& p, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Parameters& p, const json& j);
    };
#endif

#if LAP_INCLUDE_ELEMENT_SCRIPT
    template <> struct Serializer<ELEMENTS::Script>
    {
        static json
        to_json(const ELEMENTS::Script& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Script& s, const json& j);
    };
#endif
} // namespace lapCore::mmJSON
