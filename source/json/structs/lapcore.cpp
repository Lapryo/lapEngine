/*
TODO LATER-DATE:
1. Rewrite the comments for the examples
2. Rewrite the comments for the examples
3. Fully comment the code before release
4. Fix the CMakeLists to make the builds for the examples in their directories,
rather than the overall build directory

WISHLIST:
1. Snapshot functionality
2. Full console support (including handhelds like Anbernic, etc.)
3. Add debug rendering for physics system and render system overall
4. Performance checker (with time ranges and everything)

*/

#include "middleman.hpp"
#include "json/structs.hpp"

#include "resourcemanager.hpp"
#include "eutil.hpp"

namespace lapCore::mmJSON
{

    // ETYPES

    // RENDERABLE
    json
    Serializer<ETYPES::Renderable>::to_json(const ETYPES::Renderable& r,
                                            SerializeContext* ctx)
    {
        return json{{"z-layer", r.zlayer},
                    {"y-sort", r.ySort},
                    {"is-screen-space", r.isScreenSpace},
                    {"visible", r.visible},
                    {"tint", Serializer<Color>::to_json(r.tint, ctx)},
                    {"inherits-ui", r.inheritsUI},
                    {"culling", r.culling}};
    }
    void
    Serializer<ETYPES::Renderable>::from_json(ETYPES::Renderable& r,
                                              const json& j)
    {
        r.zlayer = j.value("z-layer", r.zlayer);
        r.ySort = j.value("y-sort", r.ySort);
        r.isScreenSpace = j.value("is-screen-space", r.isScreenSpace);
        r.visible = j.value("visible", r.visible);
        r.inheritsUI = j.value("inherits-ui", r.inheritsUI);
        r.culling = j.value("culling", r.culling);

        if (j.contains("tint"))
            mmJSON::Serializer<Color>::from_json(r.tint, j.at("tint"));
    }

    // AXIS2D
    json
    Serializer<ETYPES::Axis2D>::to_json(const ETYPES::Axis2D& a,
                                        SerializeContext* ctx)
    {
        switch (a)
        {
        case ETYPES::Axis2D::HORIZONTAL:
            return "horizontal";
        default:
            return "vertical";
        }
    }
    void
    Serializer<ETYPES::Axis2D>::from_json(ETYPES::Axis2D& a, const json& j)
    {
        const auto val = j.get<std::string>();

        if (val == "horizontal")
            a = ETYPES::Axis2D::HORIZONTAL;
        else
            a = ETYPES::Axis2D::VERTICAL;
    }

    // SCROLL SETTINGS
    json
    Serializer<ETYPES::ScrollSettings>::to_json(const ETYPES::ScrollSettings& s,
                                                SerializeContext* ctx)
    {
        return json{{"free-mode", s.freeMode},
                    {"direction", mmJSON::Serializer<ETYPES::Axis2D>::to_json(
                                      s.direction, ctx)},
                    {"horizontal-scrolling", s.allowHorizontalScrolling},
                    {"vertical-scrolling", s.allowVerticalScrolling},
                    {"scroll-speed", s.scrollSpeed}};
    }

    void
    Serializer<ETYPES::ScrollSettings>::from_json(ETYPES::ScrollSettings& s,
                                                  const json& j)
    {
        if (j.contains("direction"))
            mmJSON::Serializer<ETYPES::Axis2D>::from_json(s.direction,
                                                          j.at("direction"));

        s.freeMode = j.value("free-mode", s.freeMode);

        s.allowHorizontalScrolling =
            j.value("horizontal-scrolling", s.allowHorizontalScrolling);
        s.allowVerticalScrolling =
            j.value("vertical-scrolling", s.allowVerticalScrolling);
        s.scrollSpeed = j.value("scroll-speed", s.scrollSpeed);
    }

    // ANIMATED
    json
    Serializer<ETYPES::Animated>::to_json(const ETYPES::Animated& a,
                                          SerializeContext* ctx)
    {
        return json{{"active", a.active},
                    {"index", a.index},
                    {"columns", a.columns},
                    {"frame-times", a.frameTimes}};
    }
    void
    Serializer<ETYPES::Animated>::from_json(ETYPES::Animated& a, const json& j)
    {
        a.active = j.value("active", a.active);
        a.index = j.value("index", a.index);
        a.columns = j.value("columns", a.columns);
        a.frameTimes = j.value("frame-times", a.frameTimes);
    }

    // HORIZONTAL ALIGNMENT
    json
    Serializer<ETYPES::HorizontalAlignment>::to_json(
        const ETYPES::HorizontalAlignment& h, SerializeContext* ctx)
    {
        switch (h)
        {
        case ETYPES::HorizontalAlignment::MIDDLE:
            return "middle";
        case ETYPES::HorizontalAlignment::RIGHT:
            return "right";
        default:
            return "left";
        }
    }
    void
    Serializer<ETYPES::HorizontalAlignment>::from_json(
        ETYPES::HorizontalAlignment& h, const json& j)
    {
        const auto val = j.get<std::string>();

        if (val == "left")
            h = ETYPES::HorizontalAlignment::LEFT;
        else if (val == "middle")
            h = ETYPES::HorizontalAlignment::MIDDLE;
        else
            h = ETYPES::HorizontalAlignment::RIGHT;
    }

    // VERTICAL ALIGNMENT
    json
    Serializer<ETYPES::VerticalAlignment>::to_json(
        const ETYPES::VerticalAlignment& v, SerializeContext* ctx)
    {
        switch (v)
        {
        case ETYPES::VerticalAlignment::MIDDLE:
            return "middle";
        case ETYPES::VerticalAlignment::TOP:
            return "top";
        default:
            return "bottom";
        }
    }
    void
    Serializer<ETYPES::VerticalAlignment>::from_json(
        ETYPES::VerticalAlignment& v, const json& j)
    {
        const auto val = j.get<std::string>();

        if (val == "top")
            v = ETYPES::VerticalAlignment::TOP;
        else if (val == "middle")
            v = ETYPES::VerticalAlignment::MIDDLE;
        else
            v = ETYPES::VerticalAlignment::BOTTOM;
    }

    // DIRECTION2D
    json
    Serializer<ETYPES::Direction2D>::to_json(const ETYPES::Direction2D& d,
                                             SerializeContext* ctx)
    {
        switch (d)
        {
        case ETYPES::Direction2D::UP:
            return "up";
        case ETYPES::Direction2D::DOWN:
            return "down";
        case ETYPES::Direction2D::LEFT:
            return "left";
        default:
            return "right";
        }
    }
    void
    Serializer<ETYPES::Direction2D>::from_json(ETYPES::Direction2D& d,
                                               const json& j)
    {
        const auto val = j.get<std::string>();

        if (val == "up")
            d = ETYPES::Direction2D::UP;
        else if (val == "down")
            d = ETYPES::Direction2D::DOWN;
        else if (val == "left")
            d = ETYPES::Direction2D::LEFT;
        else
            d = ETYPES::Direction2D::RIGHT;
    }

    // ALIGNMENT
    json
    Serializer<ETYPES::Alignment>::to_json(const ETYPES::Alignment& a,
                                           SerializeContext* ctx)
    {
        return json{
            {"horizontal",
             mmJSON::Serializer<ETYPES::HorizontalAlignment>::to_json(
                 a.horizontal, ctx)},
            {"vertical", mmJSON::Serializer<ETYPES::VerticalAlignment>::to_json(
                             a.vertical, ctx)}};
    }

    void
    Serializer<ETYPES::Alignment>::from_json(ETYPES::Alignment& a,
                                             const json& j)
    {
        if (j.contains("horizontal"))
            mmJSON::Serializer<ETYPES::HorizontalAlignment>::from_json(
                a.horizontal, j.at("horizontal"));
        if (j.contains("vertical"))
            mmJSON::Serializer<ETYPES::VerticalAlignment>::from_json(
                a.vertical, j.at("vertical"));
    }

    // FRAME VECTOR
    json
    Serializer<ETYPES::FrameVector>::to_json(const ETYPES::FrameVector& v,
                                             SerializeContext* ctx)
    {
        return json{
            {"scale", mmJSON::Serializer<Vector2>::to_json(v.scale, ctx)},
            {"offset", mmJSON::Serializer<Vector2>::to_json(v.offset, ctx)}};
    }
    void
    Serializer<ETYPES::FrameVector>::from_json(ETYPES::FrameVector& v,
                                               const json& j)
    {
        if (j.contains("scale"))
            mmJSON::Serializer<Vector2>::from_json(v.scale, j.at("scale"));
        if (j.contains("offset"))
            mmJSON::Serializer<Vector2>::from_json(v.offset, j.at("offset"));
    }

    // PADDING
    json
    Serializer<ETYPES::Padding>::to_json(const ETYPES::Padding& p,
                                         SerializeContext* ctx)
    {
        return json{{"top", p.top},
                    {"bottom", p.bottom},
                    {"left", p.left},
                    {"right", p.right}};
    }
    void
    Serializer<ETYPES::Padding>::from_json(ETYPES::Padding& p, const json& j)
    {
        p.top = j.value("top", 0.f);
        p.bottom = j.value("bottom", 0.f);
        p.left = j.value("left", 0.f);
        p.right = j.value("right", 0.f);
    }

    // UITRANSFORM
    json
    Serializer<ETYPES::UITransform>::to_json(const ETYPES::UITransform& t,
                                             SerializeContext* ctx)
    {
        return json{
            {"position",
             mmJSON::Serializer<ETYPES::FrameVector>::to_json(t.position, ctx)},
            {"size",
             mmJSON::Serializer<ETYPES::FrameVector>::to_json(t.size, ctx)},
            {"anchor",
             mmJSON::Serializer<ETYPES::FrameVector>::to_json(t.anchor, ctx)},
            {"rotation", t.rotation}};
    }

    void
    Serializer<ETYPES::UITransform>::from_json(ETYPES::UITransform& t,
                                               const json& j)
    {
        if (j.contains("position"))
            mmJSON::Serializer<ETYPES::FrameVector>::from_json(
                t.position, j.at("position"));
        if (j.contains("size"))
            mmJSON::Serializer<ETYPES::FrameVector>::from_json(t.size,
                                                               j.at("size"));
        if (j.contains("anchor"))
            mmJSON::Serializer<ETYPES::FrameVector>::from_json(t.anchor,
                                                               j.at("anchor"));

        t.rotation = j.value("rotation", t.rotation);
    }

    // ELEMENTS

    // TRANSFORM2D
#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
    json
    Serializer<ELEMENTS::Transform2D>::to_json(const ELEMENTS::Transform2D& t,
                                               SerializeContext* ctx)
    {
        return json{
            {"position", mmJSON::Serializer<Vector2>::to_json(t.position)},
            {"scale", mmJSON::Serializer<Vector2>::to_json(t.scale)},
            {"rotation", t.rotation}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
    void
    Serializer<ELEMENTS::Transform2D>::from_json(ELEMENTS::Transform2D& t,
                                                 const json& j)
    {
        if (j.contains("position"))
            mmJSON::Serializer<Vector2>::from_json(t.position,
                                                   j.at("position"));
        if (j.contains("scale"))
            mmJSON::Serializer<Vector2>::from_json(t.scale, j.at("scale"));

        t.rotation = j.value("rotation", t.rotation);
    }
#endif

    // PHYSICS2D
#if LAP_INCLUDE_ELEMENT_PHYSICS2D
    json
    Serializer<ELEMENTS::Physics2D>::to_json(const ELEMENTS::Physics2D& p,
                                             SerializeContext* ctx)
    {
        return json{
            {"body", mmJSON::Serializer<b2BodyDef>::to_json(p.bodyDef)},
            {"shape", mmJSON::Serializer<b2ShapeDef>::to_json(p.shapeDef)},
            {"polygon", mmJSON::Serializer<b2Polygon>::to_json(p.polygon)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_PHYSICS2D
    void
    Serializer<ELEMENTS::Physics2D>::from_json(ELEMENTS::Physics2D& p,
                                               const json& j)
    {
        if (j.contains("body"))
            mmJSON::Serializer<b2BodyDef>::from_json(p.bodyDef, j.at("body"));
        if (j.contains("shape"))
            mmJSON::Serializer<b2ShapeDef>::from_json(p.shapeDef,
                                                      j.at("shape"));
        if (j.contains("polygon"))
            mmJSON::Serializer<b2Polygon>::from_json(p.polygon,
                                                     j.at("polygon"));
    }
#endif

    // SOUND POINT
#if LAP_INCLUDE_ELEMENT_SOUND_POINT
    json
    Serializer<ELEMENTS::SoundPoint>::to_json(const ELEMENTS::SoundPoint& s,
                                              SerializeContext* ctx)
    {
        return json{
            {"is-music", s.isMusic},
            {"active", s.active},
            {"cutoff-distance", s.cutoffDistance},
            {"uses-own", s.usesOwn},
            {"auto-play", s.autoPlay},
            {"audio-id", SerializeEventID(s.audioID)},
            {"positional", s.positional},
            {"target", mmJSON::Serializer<Vector2>::to_json(s.target, ctx)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_SOUND_POINT
    void
    Serializer<ELEMENTS::SoundPoint>::from_json(ELEMENTS::SoundPoint& s,
                                                const json& j)
    {
        s.isMusic = j.value("is-music", s.isMusic);
        if (j.contains("audio-id"))
            s.audioID = DeserializeEventID(j.at("audio-id"));

        s.cutoffDistance = j.value("cutoff-distance", s.cutoffDistance);
        s.active = j.value("active", s.active);
        s.usesOwn = j.value("uses-own", s.usesOwn);
        s.autoPlay = j.value("auto-play", s.autoPlay);

        s.positional = j.value("positional", s.positional);
        if (j.contains("target"))
            mmJSON::Serializer<Vector2>::from_json(s.target, j.at("target"));
    }
#endif

    // UIFRAME
#if LAP_INCLUDE_ELEMENT_UIFRAME
    json
    Serializer<ELEMENTS::UIFrame>::to_json(const ELEMENTS::UIFrame& f,
                                           SerializeContext* ctx)
    {
        return json{
            {"renderable", mmJSON::Serializer<ETYPES::Renderable>::to_json(
                               f.renderable, ctx)},
            {"transform", mmJSON::Serializer<ETYPES::UITransform>::to_json(
                              f.transform, ctx)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UIFRAME
    void
    Serializer<ELEMENTS::UIFrame>::from_json(ELEMENTS::UIFrame& f,
                                             const json& j)
    {
        if (j.contains("renderable"))
            mmJSON::Serializer<ETYPES::Renderable>::from_json(
                f.renderable, j.at("renderable"));
        if (j.contains("transform"))
            mmJSON::Serializer<ETYPES::UITransform>::from_json(
                f.transform, j.at("transform"));
    }
#endif

    // UILIST SPREADING
    json
    Serializer<ETYPES::UIListSpreading>::to_json(
        const ETYPES::UIListSpreading& s, SerializeContext* ctx)
    {
        switch (s)
        {
        case ETYPES::UIListSpreading::BUNCH_START:
            return "bunch-start";
        case ETYPES::UIListSpreading::BUNCH_MIDDLE:
            return "bunch-middle";
        case ETYPES::UIListSpreading::BUNCH_END:
            return "bunch-end";
        case ETYPES::UIListSpreading::EVENLY:
            return "evenly";
        case ETYPES::UIListSpreading::DISTANCING:
            return "distancing";
        default:
            return "bunch-start";
        }
    }
    void
    Serializer<ETYPES::UIListSpreading>::from_json(ETYPES::UIListSpreading& s,
                                                   const json& j)
    {
        const auto& value = j.get<std::string>();
        if (value == "bunch-start")
            s = ETYPES::UIListSpreading::BUNCH_START;
        else if (value == "bunch-middle")
            s = ETYPES::UIListSpreading::BUNCH_MIDDLE;
        else if (value == "bunch-end")
            s = ETYPES::UIListSpreading::BUNCH_END;
        else if (value == "evenly")
            s = ETYPES::UIListSpreading::EVENLY;
        else if (value == "distancing")
            s = ETYPES::UIListSpreading::DISTANCING;
        else
            s = ETYPES::UIListSpreading::BUNCH_START;
    }

    // UILIST
#if LAP_INCLUDE_ELEMENT_UILIST
    json
    Serializer<ELEMENTS::UIList>::to_json(const ELEMENTS::UIList& l,
                                          SerializeContext* ctx)
    {
        return json{
            {"scroll-size", mmJSON::Serializer<ETYPES::FrameVector>::to_json(
                                l.scrollSize, ctx)},
            {"display-size", mmJSON::Serializer<ETYPES::FrameVector>::to_json(
                                 l.displaySize, ctx)},
            {"settings", mmJSON::Serializer<ETYPES::ScrollSettings>::to_json(
                             l.settings, ctx)},
            {"spreading", mmJSON::Serializer<ETYPES::UIListSpreading>::to_json(
                              l.spreading, ctx)},
            {"scroll-offset", l.scrollOffset}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UILIST
    void
    Serializer<ELEMENTS::UIList>::from_json(ELEMENTS::UIList& l, const json& j)
    {
        if (j.contains("scroll-size"))
            mmJSON::Serializer<ETYPES::FrameVector>::from_json(
                l.scrollSize, j.at("scroll-size"));
        if (j.contains("display-size"))
            mmJSON::Serializer<ETYPES::FrameVector>::from_json(
                l.displaySize, j.at("display-size"));
        if (j.contains("settings"))
            mmJSON::Serializer<ETYPES::ScrollSettings>::from_json(
                l.settings, j.at("settings"));
        if (j.contains("spreading"))
            mmJSON::Serializer<ETYPES::UIListSpreading>::from_json(
                l.spreading, j.at("spreading"));

        l.scrollOffset = j.value("scroll-offset", l.scrollOffset);
    }
#endif

    // UIGRADIENT
#if LAP_INCLUDE_ELEMENT_UIGRADIENT
    json
    Serializer<ELEMENTS::UIGradient>::to_json(const ELEMENTS::UIGradient& g,
                                              SerializeContext* ctx)
    {
        std::vector<std::vector<unsigned char>> colorPts;
        for (const auto& color : g.colorPoints)
            colorPts.push_back({color.r, color.g, color.b, color.a});

        return json{{"colors-points", colorPts}, {"angle", g.angle}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UIGRADIENT
    void
    Serializer<ELEMENTS::UIGradient>::from_json(ELEMENTS::UIGradient& g,
                                                const json& j)
    {
        g.colorPoints.clear();

        if (j.contains("colors-points"))
        {
            for (const auto& colorPt : j.at("colors-points"))
            {
                g.colorPoints.push_back(
                    {colorPt[0].get<unsigned char>(), colorPt[1].get<unsigned char>(), colorPt[2].get<unsigned char>(), colorPt[3].get<unsigned char>()});
            }
        }
        g.angle = j.value("angle", g.angle);
    }
#endif

    // SPRITE
#if LAP_INCLUDE_ELEMENT_SPRITE
    json
    Serializer<ELEMENTS::Sprite>::to_json(const ELEMENTS::Sprite& s,
                                          SerializeContext* ctx)
    {
        return json{
            {"renderable",
             mmJSON::Serializer<ETYPES::Renderable>::to_json(s.renderable)},
            {"animated",
             mmJSON::Serializer<ETYPES::Animated>::to_json(s.animated)},
            {"source-rect",
             mmJSON::Serializer<Rectangle>::to_json(s.sourceRect)},
            {"dest-rect", mmJSON::Serializer<Rectangle>::to_json(s.destRect)},
            {"flip-horizontal", s.flipX},
            {"flip-vertical", s.flipY},
            {"flip-diagonal", s.flipD},
            {"texture", ctx->resources->textures.GetName(s.textureID)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_SPRITE
    void
    Serializer<ELEMENTS::Sprite>::from_json(ELEMENTS::Sprite& s, const json& j)
    {
        if (j.contains("renderable"))
            mmJSON::Serializer<ETYPES::Renderable>::from_json(
                s.renderable, j.at("renderable"));
        if (j.contains("animated"))
            mmJSON::Serializer<ETYPES::Animated>::from_json(s.animated,
                                                            j.at("animated"));

        if (j.contains("source-rect"))
            mmJSON::Serializer<Rectangle>::from_json(s.sourceRect,
                                                     j.at("source-rect"));
        if (j.contains("dest-rect"))
            mmJSON::Serializer<Rectangle>::from_json(s.destRect,
                                                     j.at("dest-rect"));

        s.flipX = j.value("flip-horizontal", s.flipX);
        s.flipY = j.value("flip-vertical", s.flipY);
        s.flipD = j.value("flip-diagonal", s.flipD);

        if (j.contains("texture"))
            s.textureID =
                entt::hashed_string{j.at("texture").get<std::string>().c_str()}
                    .value();
    }
#endif

    // UIIMAGE
#if LAP_INCLUDE_ELEMENT_UIIMAGE
    json
    Serializer<ELEMENTS::UIImage>::to_json(const ELEMENTS::UIImage& i,
                                           SerializeContext* ctx)
    {
        return json{
            {"sprite",
             mmJSON::Serializer<ELEMENTS::Sprite>::to_json(i.sprite, ctx)},
            {"transform", mmJSON::Serializer<ETYPES::UITransform>::to_json(
                              i.transform, ctx)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
    void
    Serializer<ELEMENTS::UIImage>::from_json(ELEMENTS::UIImage& i,
                                             const json& j)
    {
        if (j.contains("sprite"))
            mmJSON::Serializer<ELEMENTS::Sprite>::from_json(i.sprite,
                                                            j.at("sprite"));
        if (j.contains("transform"))
            mmJSON::Serializer<ETYPES::UITransform>::from_json(
                i.transform, j.at("transform"));
    }
#endif

    // UITEXTLABEL
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
    json
    Serializer<ELEMENTS::UITextLabel>::to_json(const ELEMENTS::UITextLabel& l,
                                               SerializeContext* ctx)
    {
        return json{
            {"frame",
             mmJSON::Serializer<ELEMENTS::UIFrame>::to_json(l.frame, ctx)},
            {"text", l.text},
            {"font", ctx->resources->fonts.GetName(l.fontID)},
            {"font-size", l.fontSize},
            {"alignment",
             mmJSON::Serializer<ETYPES::Alignment>::to_json(l.alignment, ctx)},
            {"padding",
             mmJSON::Serializer<ETYPES::Padding>::to_json(l.padding, ctx)},
            {"spacing", l.spacing},
            {"word-wrap", l.wordWrap}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
    void
    Serializer<ELEMENTS::UITextLabel>::from_json(ELEMENTS::UITextLabel& l,
                                                 const json& j)
    {
        if (j.contains("frame"))
            mmJSON::Serializer<ELEMENTS::UIFrame>::from_json(l.frame,
                                                             j.at("frame"));
        l.text = j.value("text", l.text);
        if (j.contains("font"))
            l.fontID =
                entt::hashed_string{j.at("font").get<std::string>().c_str()}
                    .value();
        l.fontSize = j.value("font-size", l.fontSize);
        l.spacing = j.value("spacing", l.spacing);
        l.wordWrap = j.value("word-wrap", l.wordWrap);

        if (j.contains("alignment"))
            mmJSON::Serializer<ETYPES::Alignment>::from_json(l.alignment,
                                                             j.at("alignment"));
        if (j.contains("padding"))
            mmJSON::Serializer<ETYPES::Padding>::from_json(l.padding,
                                                           j.at("padding"));
    }
#endif

    // UIBUTTON EVENT CALLBACKS
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    json
    Serializer<ELEMENTS::UIButtonEventCallbacks>::to_json(
        const ELEMENTS::UIButtonEventCallbacks& c, SerializeContext* ctx)
    {

        return json{{"mouse-hover", SerializeEventID(c.mouseHover)},
                    {"mouse-enter", SerializeEventID(c.mouseEnter)},
                    {"mouse-exit", SerializeEventID(c.mouseExit)},
                    {"left-click", SerializeEventID(c.leftClick)},
                    {"middle-click", SerializeEventID(c.middleClick)},
                    {"right-click", SerializeEventID(c.rightClick)}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    void
    Serializer<ELEMENTS::UIButtonEventCallbacks>::from_json(
        ELEMENTS::UIButtonEventCallbacks& c, const json& j)
    {
        if (j.contains("mouse-hover"))
            c.mouseHover = DeserializeEventID(j.at("mouse-hover"));

        if (j.contains("mouse-enter"))
            c.mouseEnter = DeserializeEventID(j.at("mouse-enter"));

        if (j.contains("mouse-exit"))
            c.mouseExit = DeserializeEventID(j.at("mouse-exit"));

        if (j.contains("left-click"))
            c.leftClick = DeserializeEventID(j.at("left-click"));

        if (j.contains("middle-click"))
            c.middleClick = DeserializeEventID(j.at("middle-click"));

        if (j.contains("right-click"))
            c.rightClick = DeserializeEventID(j.at("right-click"));
    }
#endif

    // UIBUTTON
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    json
    Serializer<ELEMENTS::UIButton>::to_json(const ELEMENTS::UIButton& b,
                                            SerializeContext* ctx)
    {
        return json{
            {"event-callbacks",
             mmJSON::Serializer<ELEMENTS::UIButtonEventCallbacks>::to_json(
                 b.eventCallbacks, ctx)},
            {"bounds",
             mmJSON::Serializer<ETYPES::UITransform>::to_json(b.bounds, ctx)},
            {"inherits-ui", b.inheritsUI},
            {"active", b.active}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
    void
    Serializer<ELEMENTS::UIButton>::from_json(ELEMENTS::UIButton& b,
                                              const json& j)
    {
        if (j.contains("event-callbacks"))
            mmJSON::Serializer<ELEMENTS::UIButtonEventCallbacks>::from_json(
                b.eventCallbacks, j.at("event-callbacks"));
        if (j.contains("bounds"))
            mmJSON::Serializer<ETYPES::UITransform>::from_json(b.bounds,
                                                               j.at("bounds"));

        b.inheritsUI = j.value("inherits-ui", b.inheritsUI);
        b.active = j.value("active", b.active);
    }
#endif

    // TAGS
#if LAP_INCLUDE_ELEMENT_TAG
    json
    Serializer<ELEMENTS::Tags>::to_json(const ELEMENTS::Tags& t,
                                        SerializeContext* ctx)
    {
        json tags = json::array();

        for (auto tag : t.tags)
            tags.push_back(SerializeEventID(tag));

        return {{"tags", std::move(tags)}};
    }
#endif

#if LAP_INCLUDE_ELEMENT_TAG
    void
    Serializer<ELEMENTS::Tags>::from_json(ELEMENTS::Tags& t, const json& j)
    {
        if (!j.contains("tags"))
            return;

        t.tags.clear();

        for (const auto& value : j.at("tags"))
            t.tags.insert(DeserializeEventID(value));
    }
#endif

    // PARAMETER
#if LAP_INCLUDE_ELEMENT_PARAMETER
    json
    Serializer<ELEMENTS::Parameter>::to_json(const ELEMENTS::Parameter& param,
                                             SerializeContext* ctx)
    {
        return json{{GET_FORMER_HASHED(param.id),
                     std::visit([](const auto& actualValue) -> json
                                { return actualValue; }, param.value)},
                    {"active", param.active}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    void
    Serializer<ELEMENTS::Parameter>::from_json(ELEMENTS::Parameter& param,
                                               const json& j)
    {
        for (const auto& [key, val] : j.items())
        {
            if (key == "active")
            {
                param.active = val.get<bool>();
                continue;
            }

            param.id = HASH_ID(key.c_str());
            if (val.is_boolean())
                param.value = val.get<bool>();
            else if (val.is_number_integer())
                param.value = val.get<int>();
            else if (val.is_number_float())
                param.value = val.get<float>();
            else if (val.is_string())
                param.value = val.get<std::string>();
            else
                EUTIL::dbgln("Unsupported parameter type: " + val.dump(),
                             ETYPES::LogType::WARNING);
        }
    }
#endif

    // PARAMETERS
#if LAP_INCLUDE_ELEMENT_PARAMETER
    json
    Serializer<ELEMENTS::Parameters>::to_json(const ELEMENTS::Parameters& p,
                                              SerializeContext* ctx)
    {
        std::vector<json> parameters;
        for (const auto& param : p.parameters)
        {
            auto paramJson =
                mmJSON::Serializer<ELEMENTS::Parameter>::to_json(param, ctx);
            parameters.push_back(paramJson);
        }

        return json{{"values", parameters}};
    }
#endif
#if LAP_INCLUDE_ELEMENT_PARAMETER
    void
    Serializer<ELEMENTS::Parameters>::from_json(ELEMENTS::Parameters& p,
                                                const json& j)
    {
        if (j.contains("values"))
        {
            std::vector<ELEMENTS::Parameter> params;
            for (const auto& paramJson : j["values"])
            {
                ELEMENTS::Parameter param;
                mmJSON::Serializer<ELEMENTS::Parameter>::from_json(param,
                                                                   paramJson);
                params.push_back(std::move(param));
            }

            p.parameters = std::move(params);
        }
    }
#endif

    // SCRIPT
#if LAP_INCLUDE_ELEMENT_SCRIPT
    json
    Serializer<ELEMENTS::Script>::to_json(const ELEMENTS::Script& s,
                                          SerializeContext* ctx)
    {
        auto serializeFunctions = [](const auto& functions) -> json
        {
            json result = json::array();

            for (auto id : functions)
                result.push_back(SerializeEventID(id));

            return result;
        };

        return json{{"functions",
                     {{"create", serializeFunctions(s.onCreateFunctions)},
                      {"update", serializeFunctions(s.onUpdateFunctions)},
                      {"destroy", serializeFunctions(s.onDestroyFunctions)}}},
                    {"active", s.active},
                    {"initiated", s.initiated}};
    }
#endif

#if LAP_INCLUDE_ELEMENT_SCRIPT
    void
    Serializer<ELEMENTS::Script>::from_json(ELEMENTS::Script& s, const json& j)
    {
        if (j.contains("functions"))
        {
            const auto& functions = j.at("functions");

            auto deserializeFunctions =
                [](const json& source, const char* key, auto& destination)
            {
                if (!source.contains(key))
                    return;

                destination.clear();

                for (const auto& value : source.at(key))
                    destination.push_back(DeserializeEventID(value));
            };

            deserializeFunctions(functions, "create", s.onCreateFunctions);

            deserializeFunctions(functions, "update", s.onUpdateFunctions);

            deserializeFunctions(functions, "destroy", s.onDestroyFunctions);
        }

        s.active = j.value("active", s.active);
        s.initiated = j.value("initiated", s.initiated);
    }
#endif
} // namespace lapCore::mmJSON
