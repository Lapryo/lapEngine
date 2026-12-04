#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_GUI_SYSTEM

#include "system.hpp"
#include "etypes.hpp"

namespace lapCore::SYSTEMS
{
    class GUISystem : public System
    {
    public:
        GUISystem(Scene* scene, unsigned int order) : System(order, scene) {}

        void
        Update(float deltaTime) override;
        void
        Connect();
        void
        Disconnect() override;
        std::string
        GetName() const override
        {
            return "gui";
        }

        void
        ResetInUIList();
        void
        MarkUIDirty(Object object);
        void
        InvalidateSubtree(Object object);
        void
        InvalidateDescendants(Object object);
        void
        ClearAllListFlags();
        void
        InvalidateRegistryDescendants(Object object);
        void
        ApplyInheritedVisibility(Object object, bool isParentVisible);
        void
        AssignListVisibility(Object object, bool isVisible);
        void
        ResolveDirtyTransforms();

    private:
        Rectangle
        ResolveUI(Object object, ETYPES::UITransform& transform);
        bool
        ApplyFlatFrameVisibility();
        void
        ApplyUIVisibility(Object object, bool parentVisible, bool hasParent);
        void
        ApplyUIVisibilityHierarchy();
        void
        ArrangeUIList(Object listObject);
        void
        ArrangeUIListElements();
        void
        HandleButtonInputs();
        void
        HandleUIListScroll(float deltaTime);


        void
        OnUIUpdated(entt::registry&, Object object);
        void
        OnListDestroyed(entt::registry&, Object object);
        void
        OnFrameDestroyed(entt::registry&, Object object);
    };
} // namespace lapCore::SYSTEMS

#endif
