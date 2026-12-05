#pragma once

#include "etypes.hpp"
#include "scene.hpp"
#include <unordered_set>
#if LAP_USE_BOX2D
#include "box2d/box2d.h"
#endif

#include <functional>
#include <variant>
#include <utility>

namespace lapCore
{

    namespace ELEMENTS
    {
        /**
         * @brief A sprite element is used to display an image/texture as a
         * physical object within the scene, different from the UIImage
         * element.
         */
#if LAP_INCLUDE_ELEMENT_SPRITE
        struct Sprite
        {
            ETYPES::Renderable renderable{}; ///< Used for rendering the sprite
            ETYPES::Animated
                animated{}; ///< Used for animation settings for the sprite

            // Not serializable, for runtime only
            Rectangle sourceRect{0, 0, 0, 0},
                destRect{0, 0, 0, 0}; ///< Used for animations primarily,
                                      ///< other uses are possible
            bool flipX = false, flipY = false,
                 flipD = false; ///< Flags for flipping the sprite
                                ///< horizontally, vertically, and diagonally

            entt::id_type textureID{
                0}; ///< The ID of the texture to be used for the sprite
        };
#endif

        /**
         * @brief A UIFrame element is used to display a rectangle onto
         * the screen. This element is essentially the core, or base, of
         * a UI hierarchy. Primarily used as either a container, or
         * simply a visual element.
         */
#if LAP_INCLUDE_ELEMENT_UIFRAME
        struct UIFrame
        {
            ETYPES::Renderable renderable{}; ///< Used for rendering the UIFrame
            ETYPES::UITransform transform{}; ///< Used to transform the
                                             ///< dimensions of the UIFrame
        };
#endif

        /**
         * @brief A UIList element is used to display a list of objects
         * containing UI elements in a vertical or horizontal layout.
         * The scrolling behavior depends on the specified settings and
         * the scroll size.
         */
#if LAP_INCLUDE_ELEMENT_UILIST
        struct UIList
        {
            ETYPES::FrameVector
                scrollSize{}; ///< Used to define the scrolling
                              ///< area of the UIList, relative
                              ///< to that of the sibling UIFrame
            ETYPES::FrameVector displaySize{}; ///< Used to define how much of
                                               ///< an element in the UIList
                                               ///< takes up the scrolling area
            ETYPES::ScrollSettings settings{}; ///< Used to define the behavior
                                               ///< of the scrolling

            ETYPES::UIListSpreading spreading{
                ETYPES::UIListSpreading::BUNCH_START}; ///< Used to define how
                                                       ///< elements are spread
                                                       ///< within the UIList

            float scrollOffset{
                0.f}; ///< Used to define the offset of the scrolling
        };
#endif

        /*
        // TODO: Implement this
        struct UIGrid
        {
            No Scrolling:
            ---------------
            |-------------|
            ||   |   |   ||
            |-------------|
            ||   |   |   ||
            |-------------|
            ||   |   |   ||
            |-------------|
            ---------------

            With Scrolling:
            ---------------
            |-------------|------
            ||   |   |   |||    |
            |-------------|------
            ||   |   |   |||    |
            |-------------|------
            ||   |   |   |||    |
            |-------------|------
            ---------------

            Scroll size essentially acts as a another layer to the
        absolute size of a frame, except its not visualized fully

            FrameVector scrollSize{};
            unsigned int rows, columns = 1;
            ScrollSettings scrollSettings{};

            // Not serializable, runtime only, readonly
            FrameVector slotSize{};
            Vector2 scrollOffset{0.f, 0.f};
        };
        */

#if LAP_INCLUDE_ELEMENT_UIGRADIENT
        struct UIGradient
        {
            std::vector<Color> colorPoints{};
            float angle{0.f};
        };
#endif

#if LAP_INCLUDE_ELEMENT_UIIMAGE
        struct UIImage
        {
            Sprite sprite{};
            ETYPES::UITransform transform{};
        };
#endif

#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
        struct UITextLabel
        {
            UIFrame frame{};

            std::string text{""};
            entt::id_type fontID{0};
            float fontSize{10.f};
            float spacing{1.f};
            bool wordWrap{false}; // Wrap within frame (respects padding).

            ETYPES::Alignment alignment{};
            ETYPES::Padding padding{};

            // Not serializable, for runtime only, readonly
            Rectangle textDrawRect{0, 0, 0, 0};
        };
#endif

#if LAP_INCLUDE_ELEMENT_UIBUTTON
        struct UIButtonEventCallbacks
        {
            entt::id_type mouseHover{0}, mouseEnter{0}, mouseExit{0},
                leftClick{0}, rightClick{0}, middleClick{0};
        };
#endif

#if LAP_INCLUDE_ELEMENT_UIBUTTON
        struct UIButton
        {
            UIButtonEventCallbacks eventCallbacks{};
            bool active{true};
            ETYPES::UITransform bounds;

            bool inheritsUI{false};
            bool inheritedActive{true};
            bool listActive{true};

            bool mouseHovering{false},
                inUIList{false}; // not serialized, used for runtime data
        };
#endif

#if LAP_INCLUDE_ELEMENT_UIBUTTON
        inline bool
        isUIButtonActive(const UIButton& b)
        {
            return b.active && b.inheritedActive &&
                   (!b.inUIList || !b.inheritsUI || b.listActive);
        }

#endif

        inline ETYPES::UITransform*
        GetUITransform(Scene* scene, Object object)
        {
#if LAP_INCLUDE_ELEMENT_UIFRAME
            if (auto* p = scene->objects.try_get<UIFrame>(object))
                return &p->transform;
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
            if (auto* p = scene->objects.try_get<UIButton>(object))
                return &p->bounds;
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
            if (auto* p = scene->objects.try_get<UIImage>(object))
                return &p->transform;
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
            if (auto* p = scene->objects.try_get<UITextLabel>(object))
                return &p->frame.transform;
#endif
            return nullptr;
        }

        inline bool
        GetUIVisible(Scene* scene, Object object)
        {
#if LAP_INCLUDE_ELEMENT_UIFRAME
            if (auto* p = scene->objects.try_get<UIFrame>(object))
                return EUTIL::isRenderableVisible(p->renderable);
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
            if (auto* p = scene->objects.try_get<UIButton>(object))
                return isUIButtonActive(*p);
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
            if (auto* p = scene->objects.try_get<UIImage>(object))
                return EUTIL::isRenderableVisible(p->sprite.renderable);
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
            if (auto* p = scene->objects.try_get<UITextLabel>(object))
                return EUTIL::isRenderableVisible(p->frame.renderable);
#endif
            return true;
        }

        inline void
        SetUIVisible(Scene* scene, Object object, bool isVisible)
        {
#if LAP_INCLUDE_ELEMENT_UIFRAME
            if (auto* p = scene->objects.try_get<UIFrame>(object))
                p->renderable.visible = isVisible;
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
            if (auto* p = scene->objects.try_get<UIButton>(object))
                p->active = isVisible;
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
            if (auto* p = scene->objects.try_get<UIImage>(object))
                p->sprite.renderable.visible = isVisible;
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
            if (auto* p = scene->objects.try_get<UITextLabel>(object))
                p->frame.renderable.visible = isVisible;
#endif
        }

        inline void
        SetUIDirty(Scene* scene, Object object)
        {
#if LAP_INCLUDE_ELEMENT_UIFRAME
            if (auto* p = scene->objects.try_get<UIFrame>(object))
                p->transform.dirty = true;
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
            if (auto* p = scene->objects.try_get<UIButton>(object))
                p->bounds.dirty = true;
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
            if (auto* p = scene->objects.try_get<UIImage>(object))
                p->transform.dirty = true;
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
            if (auto* p = scene->objects.try_get<UITextLabel>(object))
                p->frame.transform.dirty = true;
#endif
        }

        inline void
        SetUIListFlag(Scene* scene, Object object, bool inUIList)
        {
#if LAP_INCLUDE_ELEMENT_UIFRAME
            if (auto* p = scene->objects.try_get<UIFrame>(object))
                p->renderable.inUIList = inUIList;
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
            if (auto* p = scene->objects.try_get<UIButton>(object))
                p->inUIList = inUIList;
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
            if (auto* p = scene->objects.try_get<UIImage>(object))
                p->sprite.renderable.inUIList = inUIList;
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
            if (auto* p = scene->objects.try_get<UITextLabel>(object))
                p->frame.renderable.inUIList = inUIList;
#endif
        }

        inline bool
        isUIObject(Scene* scene, Object object)
        {
            return false
#if LAP_INCLUDE_ELEMENT_UIFRAME
                   || scene->objects.all_of<UIFrame>(object)
#endif
#if LAP_INCLUDE_ELEMENT_UIBUTTON
                   || scene->objects.all_of<UIButton>(object)
#endif
#if LAP_INCLUDE_ELEMENT_UITEXT_LABEL
                   || scene->objects.all_of<UITextLabel>(object)
#endif
#if LAP_INCLUDE_ELEMENT_UIIMAGE
                   || scene->objects.all_of<UIImage>(object)
#endif
                ;
        }

#if LAP_INCLUDE_ELEMENT_TRANSFORM2D
        struct Transform2D
        {
            Vector2 scale{1.f, 1.f};
            Vector2 position{0.f, 0.f};
            float rotation{0.f};
        };
#endif

#if LAP_INCLUDE_ELEMENT_PHYSICS2D
        struct Physics2D
        {
            b2BodyDef bodyDef = b2DefaultBodyDef();
            b2ShapeDef shapeDef = b2DefaultShapeDef();
            b2Polygon polygon{};
        };
#endif

#if LAP_INCLUDE_ELEMENT_SOUND_POINT
        struct SoundPoint
        {
            entt::id_type audioID{0};
            bool isMusic{false}, positional{true}, active{true}, usesOwn{true};
            float cutoffDistance{100.f};
            Vector2 target{0.f, 0.f}; // Target should be set to objects
                                      // positions such as the player

            // For runtime use only
            Music musicPlayback{};
            Sound soundPlayback{};
            bool playing{false};
            bool initialized{false};
            bool autoPlay{true};
            float fadeInElapsed{0.f}; // Runtime, not serialized
            float sceneMix{1.f};      // Runtime scene transition gain

            // Not serializeable
            std::function<void()> onStart, onPlay, onEnd;

            SoundPoint() = default;
            // Copies represent a new authored sound point, never a second owner
            // of an existing audio handle. Moves transfer playback ownership.
            SoundPoint(const SoundPoint& other)
                : audioID(other.audioID), isMusic(other.isMusic), positional(other.positional),
                  active(other.active), usesOwn(other.usesOwn), cutoffDistance(other.cutoffDistance),
                  target(other.target), autoPlay(other.autoPlay), sceneMix(other.sceneMix),
                  onStart(other.onStart), onPlay(other.onPlay), onEnd(other.onEnd) {}
            SoundPoint& operator=(const SoundPoint& other) {
                if (this != &other) { SoundPoint copy(other); Swap(copy); }
                return *this;
            }
            SoundPoint(SoundPoint&& other) noexcept { Swap(other); }
            SoundPoint& operator=(SoundPoint&& other) noexcept {
                if (this != &other) { SoundPoint moved(std::move(other)); Swap(moved); }
                return *this;
            }
            void Swap(SoundPoint& other) noexcept {
                using std::swap;
                swap(audioID, other.audioID); swap(isMusic, other.isMusic);
                swap(positional, other.positional); swap(active, other.active);
                swap(usesOwn, other.usesOwn); swap(cutoffDistance, other.cutoffDistance);
                swap(target, other.target); swap(musicPlayback, other.musicPlayback);
                swap(soundPlayback, other.soundPlayback); swap(playing, other.playing);
                swap(initialized, other.initialized); swap(autoPlay, other.autoPlay);
                swap(fadeInElapsed, other.fadeInElapsed); swap(sceneMix, other.sceneMix);
                swap(onStart, other.onStart); swap(onPlay, other.onPlay); swap(onEnd, other.onEnd);
            }
            ~SoundPoint()
            {
                if (!IsAudioDeviceReady())
                    return;

                if (isMusic)
                {
                    if (IsMusicValid(musicPlayback))
                    {
                        StopMusicStream(musicPlayback);
                        UnloadMusicStream(musicPlayback);
                        musicPlayback = {};
                    }
                }
                else
                {
                    if (IsSoundValid(soundPlayback))
                    {
                        StopSound(soundPlayback);

                        if (usesOwn)
                            UnloadSoundAlias(soundPlayback);

                        soundPlayback = {};
                    }
                }

                playing = false;
                initialized = false;
            }
        };
#endif

#if LAP_INCLUDE_ELEMENT_TAG
        struct Tags
        {
            std::unordered_set<entt::id_type> tags;
        };
#endif

#if LAP_INCLUDE_ELEMENT_PARAMETER
        using ParameterValue = std::variant<bool, int, float, std::string>;
#endif

#if LAP_INCLUDE_ELEMENT_PARAMETER
        struct Parameter
        {
            entt::id_type id{0};
            ParameterValue value{false};

            bool active{true};
        };
#endif

#if LAP_INCLUDE_ELEMENT_PARAMETER
        struct Parameters
        {
            std::vector<Parameter> parameters;
        };
#endif

#if LAP_INCLUDE_ELEMENT_SCRIPT
        struct Script
        {
            std::vector<entt::id_type> onCreateFunctions{}, onUpdateFunctions{},
                onDestroyFunctions{};

            bool active{true};
            bool initiated{false};
        };
#endif
    } // namespace ELEMENTS
} // namespace lapCore
