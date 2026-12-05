#include "systems/gui_sys.hpp"
#include "world.hpp"
#include "elements.hpp"
#include "event.hpp"
#include <algorithm>

// A drop-in replacement for gui_sys.cpp. No GUISystem header changes required.
// Scene objects are assumed to live below scene->root, as in lapEngine.

namespace lapCore::SYSTEMS
{
    namespace
    {
        Rectangle
        CanvasRect(const Scene* scene)
        {
            const auto size = scene->world->window.logical_resolution;
            return {0.f, 0.f, size.x, size.y};
        }
    } // namespace
    void
    GUISystem::InvalidateSubtree(Object object)
    {
        ELEMENTS::SetUIDirty(scene, object);

        const auto* data = scene->GetObject(object);
        if (!data)
            return;

        for (const auto& [index, child] : data->children)
            InvalidateSubtree(child);
    }

    void
    GUISystem::InvalidateDescendants(Object object)
    {
        const auto* data = scene->GetObject(object);
        if (!data)
            return;

        for (const auto& [index, child] : data->children)
            InvalidateSubtree(child);
    }

    // Used when a UIList is removed, so skipping list resets in list-free
    // scenes never leaves obsolete inUIList flags behind.
    void
    GUISystem::ClearAllListFlags()
    {
        auto& registry = scene->objects;
        for (auto [entity, frame] : registry.view<ELEMENTS::UIFrame>().each())
            frame.renderable.inUIList = false;
        for (auto [entity, button] : registry.view<ELEMENTS::UIButton>().each())
            button.inUIList = false;
        for (auto [entity, text] :
             registry.view<ELEMENTS::UITextLabel>().each())
            text.frame.renderable.inUIList = false;
        for (auto [entity, image] : registry.view<ELEMENTS::UIImage>().each())
            image.sprite.renderable.inUIList = false;
    }

    void
    GUISystem::InvalidateRegistryDescendants(Object entity)
    {
        auto& registry = scene->objects;
        const auto* node = registry.try_get<ObjectData>(entity);
        if (!node)
            return;
        for (const auto& [index, child] : node->children)
        {
            ELEMENTS::SetUIDirty(scene, child);
            InvalidateRegistryDescendants(child);
        }
    }

    void
    GUISystem::OnListDestroyed(entt::registry&, Object entity)
    {
        ClearAllListFlags();
        // Former list children must return to normal parent-relative layout.
        InvalidateRegistryDescendants(entity);
    }

    // If the UIFrame belonging to a UIList is removed, that list no longer
    // participates in arrangement. Clear stale membership as well.
    void
    GUISystem::OnFrameDestroyed(entt::registry&, Object entity)
    {
        auto& registry = scene->objects;
        if (registry.all_of<ELEMENTS::UIList>(entity))
        {
            ClearAllListFlags();
            InvalidateRegistryDescendants(entity);
        }
    }

    // Does not override a UIList's clipping decision when the parent is
    // visible. A hidden ancestor still hides everything below it.
    void
    GUISystem::ApplyInheritedVisibility(Object entity, bool parentVisible)
    {
        auto& registry = scene->objects;
        if (auto* p = registry.try_get<ELEMENTS::UIFrame>(entity))
        {
            p->renderable.inheritedVisible =
                !p->renderable.inheritsUI || parentVisible;
        }

        if (auto* p = registry.try_get<ELEMENTS::UIButton>(entity))
        {
            p->inheritedActive = !p->inheritsUI || parentVisible;
        }

        if (auto* p = registry.try_get<ELEMENTS::UITextLabel>(entity))
        {
            auto& r = p->frame.renderable;
            r.inheritedVisible = !r.inheritsUI || parentVisible;
        }

        if (auto* p = registry.try_get<ELEMENTS::UIImage>(entity))
        {
            auto& r = p->sprite.renderable;
            r.inheritedVisible = !r.inheritsUI || parentVisible;
        }
    }

    // Performs the same list-assigned visibility changes as the old helper.
    void
    GUISystem::AssignListVisibility(Object entity, bool visible)
    {
        auto& registry = scene->objects;
        if (auto* p = registry.try_get<ELEMENTS::UIFrame>(entity))
            p->renderable.listVisible = visible;

        if (auto* p = registry.try_get<ELEMENTS::UIButton>(entity))
            p->listActive = visible;

        if (auto* p = registry.try_get<ELEMENTS::UITextLabel>(entity))
            p->frame.renderable.listVisible = visible;

        if (auto* p = registry.try_get<ELEMENTS::UIImage>(entity))
            p->sprite.renderable.listVisible = visible;
    }

    void
    GUISystem::MarkUIDirty(Object object)
    {
        InvalidateSubtree(object);
    }

    void
    GUISystem::Connect()
    {
        auto& registry = scene->objects;
        registry.on_update<ELEMENTS::UIFrame>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UIButton>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UITextLabel>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UIImage>()
            .connect<&GUISystem::OnUIUpdated>(*this);

        registry.on_construct<ELEMENTS::UIFrame>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UIButton>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UITextLabel>()
            .connect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UIImage>()
            .connect<&GUISystem::OnUIUpdated>(*this);

        // Component removals are rare. Cleanup is cheaper than clearing every
        // UIFrame in scenes that contain no UILists at all.
        registry.on_destroy<ELEMENTS::UIList>()
            .connect<&GUISystem::OnListDestroyed>(*this);
        registry.on_destroy<ELEMENTS::UIFrame>()
            .connect<&GUISystem::OnFrameDestroyed>(*this);
    }

    void
    GUISystem::Disconnect()
    {
        auto& registry = scene->objects;
        registry.on_update<ELEMENTS::UIFrame>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UIButton>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UITextLabel>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_update<ELEMENTS::UIImage>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);

        registry.on_construct<ELEMENTS::UIFrame>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UIButton>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UITextLabel>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);
        registry.on_construct<ELEMENTS::UIImage>()
            .disconnect<&GUISystem::OnUIUpdated>(*this);

        registry.on_destroy<ELEMENTS::UIList>()
            .disconnect<&GUISystem::OnListDestroyed>(*this);
        registry.on_destroy<ELEMENTS::UIFrame>()
            .disconnect<&GUISystem::OnFrameDestroyed>(*this);
    }

    void
    GUISystem::OnUIUpdated(entt::registry&, Object object)
    {
        MarkUIDirty(object);
    }

    Rectangle
    GUISystem::ResolveUI(Object object, ETYPES::UITransform& transform)
    {
        if (object == scene->root)
        {
            const Rectangle rect = CanvasRect(scene);
            transform.parentAbsRect = rect;
            transform.absoluteRect = rect;
            transform.dirty = false;
            return rect;
        }

        // Most of the work in a static scene finishes here.
        if (!transform.dirty)
            return transform.absoluteRect;

        const auto* node = scene->GetObject(object);
        if (!node)
            return {};

        Rectangle parentRect{};
        if (node->parent == scene->root || node->parent == entt::null)
            parentRect = CanvasRect(scene);
        else if (auto* parentTransform =
                     ELEMENTS::GetUITransform(scene, node->parent))
            parentRect = ResolveUI(node->parent, *parentTransform);
        else
            return {}; // Matches the existing non-UI-parent behavior.

        const float w =
            parentRect.width * transform.size.scale.x + transform.size.offset.x;
        const float h = parentRect.height * transform.size.scale.y +
                        transform.size.offset.y;
        const float x =
            parentRect.x + parentRect.width * transform.position.scale.x +
            transform.position.offset.x - w * transform.anchor.scale.x;
        const float y =
            parentRect.y + parentRect.height * transform.position.scale.y +
            transform.position.offset.y - h * transform.anchor.scale.y;

        transform.parentAbsRect = parentRect;
        transform.absoluteRect = {x, y, w, h};
        transform.dirty = false;
        return transform.absoluteRect;
    }

    bool
    GUISystem::ApplyFlatFrameVisibility()
    {
        auto& registry = scene->objects;
        const auto* root = scene->GetObject(scene->root);
        if (!root)
            return false;

        const std::size_t count = root->children.size() + 1;
        if (registry.storage<ObjectData>().size() != count ||
            registry.storage<ELEMENTS::UIFrame>().size() != count ||
            !registry.storage<ELEMENTS::UIButton>().empty() ||
            !registry.storage<ELEMENTS::UITextLabel>().empty() ||
            !registry.storage<ELEMENTS::UIImage>().empty() ||
            !registry.storage<ELEMENTS::UIList>().empty())
            return false;

        const auto* rootFrame =
            registry.try_get<ELEMENTS::UIFrame>(scene->root);
        if (!rootFrame)
            return false;

        const bool parentVisible =
            EUTIL::isRenderableVisible(rootFrame->renderable);

        for (auto [entity, frame] : registry.view<ELEMENTS::UIFrame>().each())
        {
            if (entity == scene->root)
                continue;

            frame.renderable.inheritedVisible =
                !frame.renderable.inheritsUI || parentVisible;
        }
        return true;
    }

    void
    GUISystem::ResolveDirtyTransforms()
    {
        auto& registry = scene->objects;
        // Iterate tightly packed component pools. Only dirty UI elements
        // incur hierarchy lookups, parent recursion, or calculations.
        for (auto [entity, frame] : registry.view<ELEMENTS::UIFrame>().each())
            if (frame.transform.dirty)
                ResolveUI(entity, frame.transform);

        for (auto [entity, button] : registry.view<ELEMENTS::UIButton>().each())
            if (button.bounds.dirty)
                ResolveUI(entity, button.bounds);

        for (auto [entity, text] :
             registry.view<ELEMENTS::UITextLabel>().each())
            if (text.frame.transform.dirty)
                ResolveUI(entity, text.frame.transform);

        for (auto [entity, image] : registry.view<ELEMENTS::UIImage>().each())
            if (image.transform.dirty)
                ResolveUI(entity, image.transform);
    }

    void
    GUISystem::ApplyUIVisibility(Object object, bool parentVisible,
                                 bool hasParent)
    {
        const auto* node = scene->GetObject(object);
        if (!node)
            return;

        ApplyInheritedVisibility(object, hasParent ? parentVisible : true);

        const bool visible = ELEMENTS::isUIObject(scene, object)
                                 ? ELEMENTS::GetUIVisible(scene, object)
                                 : parentVisible;

        for (const auto& [index, child] : node->children)
            ApplyUIVisibility(child, visible, true);
    }

    void
    GUISystem::ApplyUIVisibilityHierarchy()
    {
        if (!ApplyFlatFrameVisibility())
            ApplyUIVisibility(scene->root, true, false);
    }

    Vector2
    GetUIListScrollSize(const ELEMENTS::UIList& list, const Rectangle& listRect)
    {
        return EUTIL::FrameVectorToVec2(list.scrollSize,
                                        {listRect.width, listRect.height});
    }

    Vector2
    GetUIListElementSize(const ELEMENTS::UIList& list,
                         const Rectangle& listRect)
    {
        const Vector2 scroll = GetUIListScrollSize(list, listRect);
        return EUTIL::FrameVectorToVec2(list.displaySize, scroll);
    }

    Rectangle
    ResolveUITransform(const ETYPES::UITransform& transform,
                       const Rectangle& parentRect)
    {
        const float w =
            parentRect.width * transform.size.scale.x + transform.size.offset.x;
        const float h = parentRect.height * transform.size.scale.y +
                        transform.size.offset.y;
        return {parentRect.x + parentRect.width * transform.position.scale.x +
                    transform.position.offset.x - w * transform.anchor.scale.x,
                parentRect.y + parentRect.height * transform.position.scale.y +
                    transform.position.offset.y - h * transform.anchor.scale.y,
                w, h};
    }

    void
    GUISystem::ResetInUIList()
    {
        // Important: RenderSystem also calls this in the supplied
        // implementation. For the flat stress test, both calls now return in
        // O(1).
        if (scene->objects.storage<ELEMENTS::UIList>().empty())
            return;
        ClearAllListFlags();
    }

    float
    GetUIListSpacing(const ELEMENTS::UIList& list, std::size_t elementCount,
                     float elementLength, float contentLength)
    {
        if (!elementCount)
            return 0.0f;

        const float free =
            std::max(0.0f, contentLength - static_cast<float>(elementCount) *
                                               elementLength);

        switch (list.spreading)
        {
        case ETYPES::UIListSpreading::EVENLY:
            return free / static_cast<float>(elementCount + 1);
        case ETYPES::UIListSpreading::DISTANCING:
            return elementCount > 1
                       ? free / static_cast<float>(elementCount - 1)
                       : 0.0f;
        default:
            return 0.0f;
        }
    }

    float
    GetUIListStartOffset(const ELEMENTS::UIList& list, std::size_t elementCount,
                         float elementLength, float contentLength,
                         float spacing)
    {
        if (!elementCount)
            return 0.0f;

        const float free =
            std::max(0.0f, contentLength - static_cast<float>(elementCount) *
                                               elementLength);

        switch (list.spreading)
        {
        case ETYPES::UIListSpreading::BUNCH_MIDDLE:
            return free * 0.5f;
        case ETYPES::UIListSpreading::BUNCH_END:
            return free;
        case ETYPES::UIListSpreading::EVENLY:
            return spacing;
        default:
            return 0.0f;
        }
    }

    namespace
    {
        // UIList gives each child a slot. Returns whether the absolute
        // rectangle changed; descendants only need invalidation in that case.
        bool
        AssignListRect(ETYPES::UITransform& transform, const Rectangle& slot)
        {
            const Rectangle rect = ResolveUITransform(transform, slot);
            const bool changed =
                !EUTIL::RectEquals(transform.absoluteRect, rect) ||
                !EUTIL::RectEquals(transform.parentAbsRect, slot);
            transform.parentAbsRect = slot;
            transform.absoluteRect = rect;
            transform.dirty = false;
            return changed;
        }
    } // namespace

    void
    GUISystem::ArrangeUIList(Object listObject)
    {
        auto& registry = scene->objects;
        auto* list = registry.try_get<ELEMENTS::UIList>(listObject);
        auto* frame = registry.try_get<ELEMENTS::UIFrame>(listObject);
        const auto* node = scene->GetObject(listObject);
        if (!list || !frame || !node)
            return;

        const Rectangle viewport = frame->transform.absoluteRect;
        const Vector2 scrollSize = GetUIListScrollSize(*list, viewport);
        const Vector2 cellSize =
            EUTIL::FrameVectorToVec2(list->displaySize, scrollSize);
        const bool vertical =
            list->settings.direction == ETYPES::Axis2D::VERTICAL;
        const float cellLength = vertical ? cellSize.y : cellSize.x;
        const float contentLength = vertical ? scrollSize.y : scrollSize.x;
        const std::size_t count = node->children.size();
        const float spacing =
            GetUIListSpacing(*list, count, cellLength, contentLength);
        const float start = GetUIListStartOffset(*list, count, cellLength,
                                                 contentLength, spacing);

        std::size_t ordinal = 0;
        for (const auto& [index, child] : node->children)
        {
            Rectangle slot{viewport.x, viewport.y, cellSize.x, cellSize.y};
            const float offset =
                start + static_cast<float>(ordinal++) * (cellLength + spacing) -
                list->scrollOffset;
            if (vertical)
                slot.y += offset;
            else
                slot.x += offset;

            const bool inViewport = CheckCollisionRecs(slot, viewport);
            bool moved = false;

            if (auto* p = registry.try_get<ELEMENTS::UIFrame>(child))
            {
                p->renderable.inUIList = true;
                moved |= AssignListRect(p->transform, slot);
            }
            if (auto* p = registry.try_get<ELEMENTS::UIButton>(child))
            {
                p->inUIList = true;
                moved |= AssignListRect(p->bounds, slot);
            }
            if (auto* p = registry.try_get<ELEMENTS::UITextLabel>(child))
            {
                p->frame.renderable.inUIList = true;
                moved |= AssignListRect(p->frame.transform, slot);
            }
            if (auto* p = registry.try_get<ELEMENTS::UIImage>(child))
            {
                p->sprite.renderable.inUIList = true;
                moved |= AssignListRect(p->transform, slot);
            }

            AssignListVisibility(child, inViewport);

            // The new child rectangle changes the coordinate system for its
            // descendants. Recompute only if the slot/rectangle has moved.
            if (moved)
                InvalidateDescendants(child);
        }

        // Nested lists use their newly assigned rectangles, not the values
        // computed before their parent list was arranged.
        for (const auto& [index, child] : node->children)
        {
            if (registry.all_of<ELEMENTS::UIList, ELEMENTS::UIFrame>(child))
                ArrangeUIList(child);
        }
    }

    void
    GUISystem::ArrangeUIListElements()
    {
        auto& registry = scene->objects;
        auto lists = registry.view<ELEMENTS::UIList, ELEMENTS::UIFrame>();
        for (auto [entity, list, frame] : lists.each())
        {
            const auto* node = scene->GetObject(entity);
            if (!node)
                continue;
            // Nested lists are processed recursively by their parent list.
            if (node->parent != entt::null &&
                registry.all_of<ELEMENTS::UIList, ELEMENTS::UIFrame>(
                    node->parent))
                continue;
            ArrangeUIList(entity);
        }
    }

    void
    GUISystem::HandleButtonInputs()
    {
        auto& registry = scene->objects;
        auto buttons = registry.view<ELEMENTS::UIButton>();
        if (buttons.begin() == buttons.end())
            return;

        const Vector2 mouse = EUTIL::GetMouseInViewportSpace(
            scene->world->window.logical_resolution);
        const bool left = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
        const bool right = IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);
        const bool middle = IsMouseButtonPressed(MOUSE_MIDDLE_BUTTON);

        for (auto [entity, button] : buttons.each())
        {
            if (!ELEMENTS::isUIButtonActive(button))
                continue;

            const bool hovered =
                CheckCollisionPointRec(mouse, button.bounds.absoluteRect);
            if (hovered)
            {
                if (left)
                {
                    EventRegistry::Fire(scene, button.eventCallbacks.leftClick,
                                        entity);
                }
                if (right)
                    EventRegistry::Fire(scene, button.eventCallbacks.rightClick,
                                        entity);
                if (middle)
                    EventRegistry::Fire(
                        scene, button.eventCallbacks.middleClick, entity);
                if (!button.mouseHovering)
                    EventRegistry::Fire(scene, button.eventCallbacks.mouseEnter,
                                        entity);

                button.mouseHovering = true;
                EventRegistry::Fire(scene, button.eventCallbacks.mouseHover,
                                    entity);
            }
            else
            {
                if (button.mouseHovering)
                    EventRegistry::Fire(scene, button.eventCallbacks.mouseExit,
                                        entity);
                button.mouseHovering = false;
            }
        }
    }

    void
    GUISystem::HandleUIListScroll(float deltaTime)
    {
        auto& registry = scene->objects;
        const float wheel = GetMouseWheelMove();
        if (wheel == 0.0f)
            return;

        const Vector2 mouse = EUTIL::GetMouseInViewportSpace(
            scene->world->window.logical_resolution);
        for (auto [entity, list, frame] :
             registry.view<ELEMENTS::UIList, ELEMENTS::UIFrame>().each())
        {
            const Rectangle viewport = frame.transform.absoluteRect;
            if (!CheckCollisionPointRec(mouse, viewport))
                continue;

            const Vector2 content = GetUIListScrollSize(list, viewport);
            const bool vertical =
                list.settings.direction == ETYPES::Axis2D::VERTICAL;
            const float maxScroll =
                std::max(0.0f, vertical ? content.y - viewport.height
                                        : content.x - viewport.width);

            list.scrollOffset = std::clamp(
                list.scrollOffset -
                    wheel * list.settings.scrollSpeed * deltaTime * 1000.0f,
                0.0f, maxScroll);
        }
    }

    void
    GUISystem::Update(float deltaTime)
    {
        auto& registry = scene->objects;
        const Rectangle viewport = CanvasRect(scene);
        const Object root = scene->root;
        auto* rootFrame = registry.try_get<ELEMENTS::UIFrame>(root);
        if (!rootFrame)
            rootFrame = &scene->AddElement<ELEMENTS::UIFrame>(root);

        if (!EUTIL::RectEquals(rootFrame->transform.absoluteRect, viewport))
            MarkUIDirty(root);

        rootFrame->transform.size.offset = {viewport.width, viewport.height};
        rootFrame->transform.parentAbsRect = viewport;
        rootFrame->transform.absoluteRect = viewport;
        rootFrame->transform.dirty = false;
        rootFrame->renderable.isScreenSpace = true;
        rootFrame->renderable.inheritsUI = true;

        // Empty UIList storage is a very common (and very cheap) fast path.
        const bool hasLists = !registry.storage<ELEMENTS::UIList>().empty();
        if (hasLists)
            ResetInUIList();

        ResolveDirtyTransforms();

        if (hasLists)
        {
            HandleUIListScroll(deltaTime);
            ArrangeUIListElements();
            // List placement can invalidate transforms of nested non-list UI.
            ResolveDirtyTransforms();
        }

        ApplyUIVisibilityHierarchy();
        HandleButtonInputs();
    }
} // namespace lapCore::SYSTEMS
