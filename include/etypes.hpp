#pragma once

#include <raylib.h>
#include <vector>

namespace lapCore::ETYPES
{
    enum class Axis2D
    {
        HORIZONTAL,
        VERTICAL
    };

    enum class HorizontalAlignment
    {
        LEFT,
        MIDDLE,
        RIGHT
    };

    enum class VerticalAlignment
    {
        TOP,
        MIDDLE,
        BOTTOM
    };

    struct Alignment
    {
        HorizontalAlignment horizontal{HorizontalAlignment::LEFT};
        VerticalAlignment vertical{VerticalAlignment::TOP};
    };

    enum class Direction2D
    {
        UP,
        DOWN,
        LEFT,
        RIGHT
    };

    template <typename T> struct Range
    {
        T upper, lower;
    };

    struct ScrollSettings
    {
        bool freeMode{false};
        Axis2D direction{Axis2D::HORIZONTAL};
        bool allowHorizontalScrolling{true};
        bool allowVerticalScrolling{true};
        float scrollSpeed{1.f};
    };

    struct FrameVector
    {
        Vector2 scale{0.f, 0.f};
        Vector2 offset{0.f, 0.f};
    };

    struct FrameRectangle // TODO: Needs JSON implementation
    {
        FrameVector position;
        FrameVector size;
    };

    struct Padding
    {
        float top{0.f}, bottom{0.f}, left{0.f}, right{0.f};
    };

    enum class UIListSpreading
    {
        BUNCH_START,  // 1 - 2 - 3 --
        BUNCH_MIDDLE, // - 1 - 2 - 3 -
        BUNCH_END,    // -- 1 - 2 - 3
        EVENLY,       // - 1 - 2 - 3 - .. NOT THE SAME AS BUNCH_MIDDLE,
                        // ELEMENTS ARE DISTRIBUTED EQUALLY WITH SPACE ON
                        // BOTH ENDS
        DISTANCING    // 1 -- 2 -- 3
    };

    struct UITransform
    {
        // Should I store parent absolute position + size here?
        Rectangle parentAbsRect{};
        Rectangle absoluteRect{};

        FrameVector position{};
        FrameVector size{};
        FrameVector anchor{};
        float rotation{0.f};

        bool dirty{true}; // If true, the parentAbsRect and absoluteRect
                            // will be recalculated on the next update
    };

    struct Renderable
    {
        // Not to be changed, i mean you can, but it wont do anything,
        // itll just be overwritten by the render system
        Rectangle drawRect{0, 0, 0, 0};

        int zlayer{0}, ySort{0};
        bool isScreenSpace{false};
        bool visible{true};
        bool inheritedVisible{true};
        bool listVisible{true};
        Color tint{255, 255, 255, 255};

        bool inheritsUI{false};

        bool culling = true;

        // Not serializable, only for runtime
        bool inUIList{false};
    };

    struct Animated
    {
        bool active{true};
        unsigned int index{0}, columns{0};
        std::vector<float> frameTimes{0.f};
    };
    enum class DebugLevel
    {
        NONE,   // As the name suggests, nothing will be printed
        LOW,    // Minimal debugging information (only errors)
        MEDIUM, // Moderate debugging information (errors, warnings &
                // notices)
        HIGH,   // Extensive debugging information, covers nearly
                // everything (errors, warnings, notices, info)
    };

    enum class LogType
    {
        INFO,
        NOTICE,
        WARNING,
        ERROR
    };

    enum class SuccessType
    {
        SUCCESS,
        PARTIAL,
        FAILURE
    };

    enum class ShiftMode
    {
        CLUMPING,
        SUBSEQUENT
    };

    inline constexpr DebugLevel DefaultDebugLevel = DebugLevel::HIGH;
} // namespace lapCore::ETYPES
