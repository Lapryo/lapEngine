#pragma once

#include "types.hpp"

#include "system.hpp"
#include <algorithm>
#include <utility>
#include <unordered_set>
#include <functional>
#include "component_storage.hpp"
#include "project/project.hpp"
#include "eutil.hpp"

namespace lapCore
{
    struct World;

    struct ObjectData
    {
        entt::id_type id = 0;
        Object parent = entt::null;
        std::map<unsigned int, Object> children;
        int index = -1;
    };

    struct Scene
    {
        Scene(World* world);
        Scene(World* world, const ProjectSceneData& data);
        ~Scene();

        Color backgroundColor = BLACK;

        Object
        AddObject(const ProjectObjectData& data);
        Object
        AddPrefabObject(ProjectInstancedPrefabData& data);

        Object
        CloneObject(Object object, ObjectData newData);
        Object
        CloneObjectFromRegistry(Object otherObject,
                                const entt::registry& otherRegistry,
                                ObjectData newData);
        Object
        AddPrefab(Object prefabObject, ObjectData newData);

        // Adds an object to the root object of the scene
        Object
        AddObject(entt::id_type id, int index = -1,
                  ETYPES::ShiftMode shiftMode = ETYPES::ShiftMode::CLUMPING);

        // Adds an object to the scene with a specified parent and index
        Object
        AddObject(entt::id_type id, Object parent, int index = -1,
                  ETYPES::ShiftMode shiftMode = ETYPES::ShiftMode::CLUMPING);

        // Gets all objects with a specific id
        std::vector<Object>
        FindObjects(entt::id_type id);

        // Gets the first object with a specific id (the one closest to the
        // root)
        Object
        FindFirstObject(entt::id_type id);

        // Gets all children of a specific parent
        std::vector<Object>
        GetChildren(Object parent);

        // Gets the child at a specific index
        Object
        FindChild(Object parent, unsigned int index = -1);

        // Gets all children of a specific parent with the same ids
        std::vector<Object>
        FindChildren(Object parent, entt::id_type id);

        // Finds the first child with a specific id under a specific parent (the
        // one with the lowest index)
        Object
        FindFirstChild(Object parent, entt::id_type id);

        // Removes an object and all of its descendants from the scene
        bool
        RemoveObject(Object object,
                     ETYPES::ShiftMode shiftMode = ETYPES::ShiftMode::CLUMPING);

        // Reparents an object and all of its descendants to a new parent
        bool
        ReparentObject(
            Object object, Object newParent,
            ETYPES::ShiftMode startShiftMode = ETYPES::ShiftMode::CLUMPING,
            ETYPES::ShiftMode endShiftMode = ETYPES::ShiftMode::CLUMPING);

        // Gets the object data for a specific object
        ObjectData*
        GetObject(Object object);

        void
        Update(float delta, RenderTexture2D& target);

        // Present the existing render target and poll window/input events
        // without running any scene systems (e.g. while simulation is paused).
        void
        Present(const RenderTexture2D& target);

        template <typename System, typename... Args>
        System*
        AddSystem(int order, Args&&... args)
        {
            if (order == -1)
                order = systems.empty() ? 0 : systems.rbegin()->first + 1;
            auto sys = std::make_unique<System>(this, order,
                                                std::forward<Args>(args)...);
            auto ptr = sys.get();
            if constexpr (requires(System& t) { t.Connect(); })
                sys->Connect();

            // Replacing a system must not leave its EnTT callbacks connected.
            auto previous = systems.find(order);
            if (previous != systems.end() && previous->second)
                previous->second->Disconnect();
            systems[order] = std::move(sys);
            return ptr;
        }

        template <typename System>
        System*
        FindSystem()
        {
            for (const auto& [order, systemPtr] : systems)
            {
                if (System* foundSystem =
                        dynamic_cast<System*>(systemPtr.get()))
                {
                    return foundSystem;
                }
            }

            return nullptr;
        }

        template <typename System>
        bool
        RemoveSystem()
        {
            auto sys = FindSystem<System>();
            if (sys)
            {
                sys->Disconnect();
                systems.erase(std::find_if(
                    systems.begin(), systems.end(), [sys](const auto& pair)
                    { return pair.second.get() == sys; }));
                return true;
            }
            return false;
        }

        template <typename Element, typename... ElementArgs>
        Element&
        AddElement(Object object, ElementArgs&&... args)
        {
            detail::RegisterComponentStorage<Element>();
            return objects.emplace<Element>(object,
                                            std::forward<ElementArgs>(args)...);
        }

        template <typename Element>
        Element*
        CloneElement(Object srcObject, Object dstObject)
        {
            auto element = FindElement<Element>(srcObject);
            if (element)
                return &AddElement<Element>(dstObject, *element);
            return nullptr;
        }

        template <typename Element>
        void
        RemoveElement(Object object)
        {
            if (!objects.valid(object)) return;
            BeforeRemoveElement(object, entt::type_hash<Element>::value());
            if (objects.valid(object)) objects.remove<Element>(object);
        }

        template <typename Element>
        Element*
        FindElement(Object object)
        {
            return objects.valid(object) ? objects.try_get<Element>(object) : nullptr;
        }

        World* world;
        entt::id_type id = 0;

        std::map<int, std::unique_ptr<System>> systems;
        entt::registry objects;

        Object root = entt::null;
        std::unordered_set<Object> removing;
        void BeforeRemoveElement(Object object, entt::id_type component);

        ProjectSceneData
        toData();

#ifdef LAP_DEBUG
        std::unordered_map<std::string, double> timers;
#endif
    };
} // namespace lapCore
