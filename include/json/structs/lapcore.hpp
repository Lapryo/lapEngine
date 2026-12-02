#pragma once

#include "project/project.hpp"
#include "elements.hpp"

namespace lapCore::mmJSON
{
    // EUTIL
    using json = nlohmann::json;

    template <> struct Serializer<EUTIL::Renderable>
    {
        static json
        to_json(const EUTIL::Renderable& r, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Renderable& r, const json& j);
    };

    template <> struct Serializer<EUTIL::Axis2D>
    {
        static json
        to_json(const EUTIL::Axis2D& a, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Axis2D& a, const json& j);
    };

    template <> struct Serializer<EUTIL::ScrollSettings>
    {
        static json
        to_json(const EUTIL::ScrollSettings& s,
                SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::ScrollSettings& s, const json& j);
    };

    template <> struct Serializer<EUTIL::Animated>
    {
        static json
        to_json(const EUTIL::Animated& a, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Animated& a, const json& j);
    };

    template <> struct Serializer<EUTIL::HorizontalAlignment>
    {
        static json
        to_json(const EUTIL::HorizontalAlignment& h,
                SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::HorizontalAlignment& h, const json& j);
    };

    template <> struct Serializer<EUTIL::VerticalAlignment>
    {
        static json
        to_json(const EUTIL::VerticalAlignment& v,
                SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::VerticalAlignment& v, const json& j);
    };

    template <> struct Serializer<EUTIL::Direction2D>
    {
        static json
        to_json(const EUTIL::Direction2D& d, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Direction2D& d, const json& j);
    };

    template <> struct Serializer<EUTIL::Alignment>
    {
        static json
        to_json(const EUTIL::Alignment& a, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Alignment& a, const json& j);
    };

    template <> struct Serializer<EUTIL::FrameVector>
    {
        static json
        to_json(const EUTIL::FrameVector& v, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::FrameVector& v, const json& j);
    };

    template <> struct Serializer<EUTIL::Padding>
    {
        static json
        to_json(const EUTIL::Padding& p, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::Padding& p, const json& j);
    };

    template <> struct Serializer<EUTIL::UITransform>
    {
        static json
        to_json(const EUTIL::UITransform& t, SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::UITransform& t, const json& j);
    };

    // ELEMENTS

    template <> struct Serializer<ELEMENTS::Transform2D>
    {
        static json
        to_json(const ELEMENTS::Transform2D& t,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Transform2D& t, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Physics2D>
    {
        static json
        to_json(const ELEMENTS::Physics2D& p, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Physics2D& p, const json& j);
    };

    template <> struct Serializer<ELEMENTS::SoundPoint>
    {
        static json
        to_json(const ELEMENTS::SoundPoint& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::SoundPoint& s, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIFrame>
    {
        static json
        to_json(const ELEMENTS::UIFrame& f, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIFrame& f, const json& j);
    };

    template <> struct Serializer<EUTIL::UIListSpreading>
    {
        static json
        to_json(const EUTIL::UIListSpreading& s,
                SerializeContext* ctx = nullptr);
        static void
        from_json(EUTIL::UIListSpreading& s, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIList>
    {
        static json
        to_json(const ELEMENTS::UIList& l, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIList& l, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIGradient>
    {
        static json
        to_json(const ELEMENTS::UIGradient& g, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIGradient& g, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Sprite>
    {
        static json
        to_json(const ELEMENTS::Sprite& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Sprite& s, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIImage>
    {
        static json
        to_json(const ELEMENTS::UIImage& i, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIImage& i, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UITextLabel>
    {
        static json
        to_json(const ELEMENTS::UITextLabel& l,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UITextLabel& l, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIButtonEventCallbacks>
    {
        static json
        to_json(const ELEMENTS::UIButtonEventCallbacks& c,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIButtonEventCallbacks& c, const json& j);
    };

    template <> struct Serializer<ELEMENTS::UIButton>
    {
        static json
        to_json(const ELEMENTS::UIButton& b, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::UIButton& b, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Tags>
    {
        static json
        to_json(const ELEMENTS::Tags& t, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Tags& t, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Parameter>
    {
        static json
        to_json(const ELEMENTS::Parameter& param,
                SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Parameter& param, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Parameters>
    {
        static json
        to_json(const ELEMENTS::Parameters& p, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Parameters& p, const json& j);
    };

    template <> struct Serializer<ELEMENTS::Script>
    {
        static json
        to_json(const ELEMENTS::Script& s, SerializeContext* ctx = nullptr);
        static void
        from_json(ELEMENTS::Script& s, const json& j);
    };
} // namespace lapCore::mmJSON