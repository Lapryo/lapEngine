#include "scene.hpp"
#include "world.hpp"
#include "systems.hpp"
#include "event.hpp"
#include "elements.hpp"

#include "middleman.hpp"

#include <iostream>
#include <unordered_set>

#ifdef LAP_DEBUG
#include "debugger.hpp"
#endif

namespace lapCore
{
    Object
    Scene::AddObject(const ProjectObjectData& data)
    {
        // TODO: By default, we'll get the closest index, or the one closest to
        // the root, but maybe add a queue in the future that'll wait for the
        // parents to exist (with timeouts of course)
        auto parent = (data.parent.empty())
                          ? this->root
                          : FindFirstObject(HASH_ID(data.parent.c_str()));
        auto object = AddObject(HASH_ID(data.name.c_str()), parent, data.index);

        if (object == entt::null) return object;
        for (const auto& elementData : data.elements)
        {
            if (!elementData) continue;
            auto entry = Middleman::TryGet(elementData->GetTypeID());
            if (!entry)
                continue;
            try { entry->emplace(objects, object, elementData->GetRawData()); }
            catch (...) { RemoveObject(object); throw; }
        }

        return object;
    }

    Object
    Scene::AddPrefabObject(ProjectInstancedPrefabData& data)
    {
        auto object = AddObject(data.objectData);
        if (object == entt::null) return object;
        for (auto& childData : data.children)
        {
            auto obj = AddPrefabObject(childData);
            childData.objectData.object = obj;
        }

        return object;
    }

    Object
    Scene::CloneObject(Object object, ObjectData newData)
    {
        return CloneObjectFromRegistry(object, objects, newData);
    }

    Object
    Scene::CloneObjectFromRegistry(Object otherObject,
                                   const entt::registry& otherRegistry,
                                   ObjectData newData)
    {
        const auto* sourceData = otherRegistry.try_get<ObjectData>(otherObject);
        if (!sourceData)
            return entt::null;

        if (&otherRegistry == &objects) {
            std::unordered_set<Object> visited;
            for (auto p = newData.parent; p != entt::null;) {
                if (p == otherObject || !visited.insert(p).second) return entt::null;
                auto* d = GetObject(p);
                if (!d) return entt::null;
                p = d->parent;
            }
        }
        // Copy the children before adding anything to the registry.
        // This prevents same-registry cloning from modifying our iteration.
        auto children = sourceData->children;

        // Create the cloned object.
        Object object = AddObject(newData.id, newData.parent, newData.index);

        if (object == entt::null)
            return entt::null;

        // Copy all components without knowing their types.
        for (auto&& [id, storage] : otherRegistry.storage())
        {
            // ObjectData is managed by AddObject.
            if (id == entt::type_hash<ObjectData>::value())
                continue;

            if (!storage.contains(otherObject))
                continue;

            auto* destination = objects.storage(id);

            if (!destination)
            {
                if (auto factory = detail::storageFactories.find(id); factory != detail::storageFactories.end()) {
                    factory->second(objects);
                    destination = objects.storage(id);
                }
                if (!destination) {
                    RemoveObject(object);
                    throw std::runtime_error("Cannot clone unregistered component storage: " + std::to_string(id));
                }
            }

            destination->push(object, storage.value(otherObject));
            if (!destination->contains(object)) {
                RemoveObject(object);
                throw std::runtime_error("Component cannot be copied: " + std::to_string(id));
            }
        }

        // Clone descendants recursively.
        for (const auto& [index, child] : children)
        {
            const auto* childData = otherRegistry.try_get<ObjectData>(child);
            if (!childData)
                continue;

            ObjectData data{};
            data.id = childData->id;
            data.parent = object;
            data.index = static_cast<int>(index);

            CloneObjectFromRegistry(child, otherRegistry, data);
        }

        return object;
    }

    Object
    Scene::AddPrefab(Object prefabObject, ObjectData newData)
    {
        if (!world || !world->prefabs)
            return entt::null;

        return CloneObjectFromRegistry(prefabObject, world->prefabs->objects,
                                       newData);
    }

    Scene::Scene(World* owningWorld) : world(owningWorld), id(0)
    {
        root = objects.create();
        AddElement<ObjectData>(
            root, ObjectData{HASH_ID("__root__"), entt::null, {}, -1});
    }

    Scene::Scene(World* owningWorld, const ProjectSceneData& data)
        : Scene(owningWorld)
    {
        id = HASH_ID(data.name.c_str());
        backgroundColor = data.backgroundColor;

        // Populate the registry only once. Other scenes stay fully constructed
        // and do not need component serialization/restoration when selected.
        for (const auto& objectData : data.objects)
            AddObject(objectData);

        for (auto prefabData : data.instancedPrefabs)
            AddPrefabObject(prefabData);

        // Systems are installed once per scene, not each time it becomes
        // active.
        for (const auto& systemData : data.systems)
        {
            if (systemData.type == "render")
            {
#if LAP_INCLUDE_RENDER_SYSTEM
                AddSystem<SYSTEMS::RenderSystem>(systemData.order);
#else
                EUTIL::dbgln(
                    "Built-in render system disabled; skipping project system.",
                    ETYPES::LogType::WARNING);
#endif
                continue;
            }
            if (systemData.type == "physics")
            {
#if LAP_INCLUDE_PHYSICS_SYSTEM
                AddSystem<SYSTEMS::PhysicsSystem>(systemData.order);
#else
                EUTIL::dbgln("Built-in physics system disabled; skipping "
                             "project system.",
                             ETYPES::LogType::WARNING);
#endif
                continue;
            }
            if (systemData.type == "sound")
            {
#if LAP_INCLUDE_SOUND_SYSTEM
                AddSystem<SYSTEMS::SoundSystem>(systemData.order);
#else
                EUTIL::dbgln(
                    "Built-in sound system disabled; skipping project system.",
                    ETYPES::LogType::WARNING);
#endif
                continue;
            }
            if (systemData.type == "gui")
            {
#if LAP_INCLUDE_GUI_SYSTEM
                AddSystem<SYSTEMS::GUISystem>(systemData.order);
#else
                EUTIL::dbgln(
                    "Built-in gui system disabled; skipping project system.",
                    ETYPES::LogType::WARNING);
#endif
                continue;
            }
            if (systemData.type == "input")
            {
#if LAP_INCLUDE_INPUT_SYSTEM
                AddSystem<SYSTEMS::InputSystem>(systemData.order);
#else
                EUTIL::dbgln(
                    "Built-in input system disabled; skipping project system.",
                    ETYPES::LogType::WARNING);
#endif
                continue;
            }
            if (systemData.type == "script")
            {
#if LAP_INCLUDE_SCRIPT_SYSTEM
                AddSystem<SYSTEMS::ScriptSystem>(systemData.order);
#else
                EUTIL::dbgln(
                    "Built-in script system disabled; skipping project system.",
                    ETYPES::LogType::WARNING);
#endif
                continue;
            }
            EUTIL::dbgln("Unknown system type: " + systemData.type,
                         ETYPES::LogType::WARNING);
        }
    }

    Scene::~Scene()
    {
#if LAP_INCLUDE_SCRIPT_SYSTEM
        if (auto* script = FindSystem<SYSTEMS::ScriptSystem>()) {
            try { script->OnDestroy(); }
            catch (...) { std::cerr << "Script destruction callback failed\n"; }
        }
#endif
        EventRegistry::Disconnect(this);

        // Disconnect signals before destroying system owners OR components.
        // Otherwise EnTT callbacks may point at freed systems or traverse a
        // partially cleared ObjectData hierarchy (the previous crash path).
        for (auto& [order, system] : systems)
            if (system)
                system->Disconnect();
        systems.clear();
        objects.clear();
    }

    Object
    Scene::AddObject(entt::id_type id, int index, ETYPES::ShiftMode shiftMode)
    {
        return AddObject(id, root, index, shiftMode);
    }

    Object
    Scene::AddObject(entt::id_type id, Object parent, int index,
                     ETYPES::ShiftMode shiftMode)
    {
        auto* parentData = GetObject(parent);

        if (!parentData || index < -1 || removing.contains(parent))
            return entt::null;

        unsigned int newIndex;

        if (index == -1)
        {
            if (parentData->children.empty())
            {
                newIndex = 0;
            }
            else
            {
                auto lastIndex = parentData->children.rbegin()->first;

                if (lastIndex >= INT_MAX)
                    return entt::null;

                newIndex = lastIndex + 1;
            }
        }
        else
        {
            newIndex = static_cast<unsigned int>(index);
            // ObjectData::index is signed; do not shift beyond its range.
            if (!parentData->children.empty() && parentData->children.rbegin()->first >= INT_MAX)
                return entt::null;
        }

        auto object = objects.create();

        ObjectData data{};
        data.id = id;
        data.parent = parent;
        data.index = newIndex;

        AddElement<ObjectData>(object, data);

        // Reacquire after possible component storage reallocation.
        parentData = GetObject(parent);

        if (index == -1)
        {
            // Appending does not affect existing indices.
            parentData->children.emplace_hint(parentData->children.end(),
                                              newIndex, object);
        }
        else
        {
            EUTIL::ShiftMap(parentData->children, shiftMode, newIndex, object,
                            true);

            // Only needed when an existing child may have shifted.
            for (const auto& [childIndex, child] : parentData->children)
            {
                GetObject(child)->index = childIndex;
            }
        }

        return object;
    }

    std::vector<Object>
    Scene::FindObjects(entt::id_type id)
    {
        auto view = objects.view<ObjectData>();
        std::vector<Object> result;

        for (auto entity : view)
        {
            auto& data = view.get<ObjectData>(entity);
            if (data.id == id)
            {
                result.push_back(entity);
            }
        }

        return result;
    }

    Object
    Scene::FindFirstObject(entt::id_type id)
    {
        auto view = FindObjects(id);

        // Get the one closest to the root
        Object closestObject = entt::null;
        int closestDepth = INT_MAX;

        for (const auto& object : view)
        {
            int depth = 0;
            auto current = object;

            std::unordered_set<Object> visited;
            while (current != root && current != entt::null && visited.insert(current).second)
            {
                auto* data = GetObject(current);
                if (!data)
                    break;
                current = data->parent;
                depth++;
            }

            if (depth < closestDepth)
            {
                closestDepth = depth;
                closestObject = object;
            }
        }

        return closestObject;
    }

    std::vector<Object>
    Scene::GetChildren(Object parent)
    {
        auto parentData = GetObject(parent);
        if (!parentData)
            return {};

        auto result = std::vector<Object>();
        for (const auto& [index, child] : parentData->children)
        {
            result.push_back(child);
        }

        return result;
    }

    Object
    Scene::FindChild(Object parent, unsigned int index)
    {
        auto parentData = GetObject(parent);
        if (!parentData)
            return entt::null;

        auto it = parentData->children.find(index);
        if (it != parentData->children.end())
            return it->second;

        return entt::null;
    }

    std::vector<Object>
    Scene::FindChildren(Object parent, entt::id_type id)
    {
        auto parentData = GetObject(parent);
        if (!parentData)
            return {};

        std::vector<Object> result;
        for (const auto& [index, child] : parentData->children)
        {
            auto* childData = GetObject(child);
            if (childData && childData->id == id)
            {
                result.push_back(child);
            }
        }

        return result;
    }

    Object
    Scene::FindFirstChild(Object parent, entt::id_type id)
    {
        auto parentData = GetObject(parent);
        if (!parentData)
            return entt::null;

        for (const auto& [index, child] : parentData->children)
        {
            auto* childData = GetObject(child);
            if (childData && childData->id == id)
            {
                return child;
            }
        }

        return entt::null;
    }

    static void SyncChildren(Scene& scene, ObjectData& parent)
    {
        for (const auto& [index, child] : parent.children)
            if (auto* data = scene.GetObject(child)) data->index = static_cast<int>(index);
    }

    bool
    Scene::RemoveObject(Object object, ETYPES::ShiftMode shiftMode)
    {
        if (object == root || !GetObject(object) || !removing.insert(object).second)
            return false;
        struct Guard { std::unordered_set<Object>& set; Object object; ~Guard(){set.erase(object);} } guard{removing, object};
        const auto children = GetChildren(object);
        for (auto child : children) RemoveObject(child);
#if LAP_INCLUDE_SCRIPT_SYSTEM
        if (auto* script = FindSystem<SYSTEMS::ScriptSystem>()) script->OnDestroyObject(object);
#endif
        auto* data = GetObject(object);
        if (!data) return false;
        if (auto* parent = GetObject(data->parent)) {
            EUTIL::ShiftMap(parent->children, shiftMode, data->index, Object{}, false);
            SyncChildren(*this, *parent);
        }
        EventRegistry::Disconnect(this, object);
        objects.destroy(object);
        return true;
    }

    bool
    Scene::ReparentObject(Object object, Object newParent,
                          ETYPES::ShiftMode startShiftMode,
                          ETYPES::ShiftMode endShiftMode)
    {
        auto* data = GetObject(object);
        auto* destination = GetObject(newParent);
        if (!data || !destination || object == root || removing.contains(object) || removing.contains(newParent)) return false;
        std::unordered_set<Object> visited;
        for (auto current = newParent; current != entt::null;) {
            if (current == object || !visited.insert(current).second) return false;
            auto* ancestor = GetObject(current);
            if (!ancestor) return false;
            current = ancestor->parent;
        }
        if (data->parent == newParent) return true;
        auto* old = GetObject(data->parent);
        auto next = destination->children.empty() ? 0u : destination->children.rbegin()->first + 1u;
        if (next > INT_MAX || (!destination->children.empty() && next == 0)) return false;
        EUTIL::ShiftMap(destination->children, endShiftMode, next, object, true);
        if (old) {
            EUTIL::ShiftMap(old->children, startShiftMode, data->index, Object{}, false);
            SyncChildren(*this, *old);
        }
        data->parent = newParent;
        data->index = static_cast<int>(next);
        return true;
    }

    void Scene::BeforeRemoveElement(Object object, entt::id_type component)
    {
#if LAP_INCLUDE_SCRIPT_SYSTEM
        if (component == entt::type_hash<ELEMENTS::Script>::value())
            if (auto* script = FindSystem<SYSTEMS::ScriptSystem>()) script->OnDestroyObject(object);
#endif
    }

    ObjectData*
    Scene::GetObject(Object object)
    {
        return FindElement<ObjectData>(object);
    }

    void
    Scene::Update(float deltaTime, RenderTexture2D& target)
    {
        /// Draw to render texture first
        BeginTextureMode(target);
        ClearBackground(this->backgroundColor);

        for (auto& [order, system] : systems)
        {
            if (!system || !system->active)
                continue;

#ifdef LAP_DEBUG
            auto now = GetTime();
#endif

            system->Update(deltaTime);

#ifdef LAP_DEBUG
            auto time = GetTime() - now;
            timers[system->GetName()] = time;
#endif
        }

        EndTextureMode();

        Present(target);
    }

    void
    Scene::Present(const RenderTexture2D& target)
    {
        // Draw to the screen with the render texture afterwards
        BeginDrawing();
        ClearBackground(BLACK);

        // Makes the window letterboxed/pillarboxed to maintain the aspect ratio
        // of the logical resolution
        int screenW = GetScreenWidth();
        int screenH = GetScreenHeight();
        float screenAspect = (float)screenW / screenH;
        float targetAspect = (float)world->window.logical_resolution.x /
                             world->window.logical_resolution.y;

        int drawWidth, drawHeight;
        int offsetX, offsetY;

        if (screenAspect > targetAspect)
        {
            // window is wider than logical
            drawHeight = screenH;
            drawWidth = (int)(screenH * targetAspect);
            offsetX = (screenW - drawWidth) / 2;
            offsetY = 0;
        }
        else
        {
            // window is taller than logical
            drawWidth = screenW;
            drawHeight = (int)(screenW / targetAspect);
            offsetX = 0;
            offsetY = (screenH - drawHeight) / 2;
        }

        // Draw the render texture to the screen, scaling it
        DrawTexturePro(target.texture,
                       {0.0f, 0.0f, (float)target.texture.width,
                        -(float)target.texture.height}, // source rect (flip y)
                       {(float)offsetX, (float)offsetY, (float)drawWidth,
                        (float)drawHeight}, // dest rect
                       {0.0f, 0.0f},        // origin
                       0.0f,                // rotation
                       WHITE);

        // TODO: Here we can draw a custom debug menu with system times, etc. if
        // needed for developers This option can be toggleable and is checked
        // via the App class

#ifdef LAP_DEBUG

        if (IsKeyPressed(KEY_F3))
            world->showDebug = !world->showDebug;
        if (world->showDebug)
            DebuggerGUI::Draw(this);

#endif

        if (world->postDrawCallback)
            world->postDrawCallback();
        EndDrawing();
    }

    ProjectSceneData
    Scene::toData()
    {
        ProjectSceneData data;

        data.name = GET_FORMER_HASHED(this->id);
        data.backgroundColor = this->backgroundColor;

        // Serialize systems.
        for (const auto& [order, system] : systems)
        {
            if (!system)
                continue;

            ProjectSystemData systemData;
            systemData.order = system->order;
            systemData.type = system->GetName();

            data.systems.push_back(std::move(systemData));
        }

        // Serialize objects.
        for (auto [object, objectData] : objects.view<ObjectData>().each())
        {
            if (object == root)
                continue;

            ProjectObjectData projectObjData;

            projectObjData.object = object;
            projectObjData.name = GET_FORMER_HASHED(objectData.id);
            projectObjData.index = objectData.index;

            if (objectData.parent == root)
            {
                projectObjData.parent = "";
            }
            else
            {
                if (objectData.parent == entt::null)
                    continue;
                auto* parentData = GetObject(objectData.parent);

                if (!parentData)
                {
                    std::cerr << "Invalid parent for object "
                              << projectObjData.name << '\n';
                    continue;
                }

                projectObjData.parent = GET_FORMER_HASHED(parentData->id);
            }

            SerializeContext ctx;
            ctx.resources = &world->resources;
            ctx.objectName = projectObjData.name;

            // Serialize every registered component.
            for (auto&& [type, storage] : objects.storage())
            {
                if (type == GetTypeID<ObjectData>())
                    continue;

                if (!storage.contains(object))
                    continue;

                auto* entry = Middleman::TryGet(type);

                if (!entry)
                    continue;

                json elementJson;

                try
                {
                    elementJson = entry->serialize(storage.value(object), &ctx);

                    auto elementData =
                        entry->create_project_data(elementJson, entry->name);

                    if (elementData)
                        projectObjData.elements.push_back(
                            std::move(elementData));
                }
                catch (const lapCore::json::exception& e)
                {
                    std::cerr << "\n[SCENE SERIALIZATION ERROR]\n"
                              << "Scene: " << data.name << '\n'
                              << "Object: " << projectObjData.name << '\n'
                              << "Element: " << entry->name << '\n'
                              << "Error: " << e.what() << '\n'
                              << "Serialized JSON:\n"
                              << elementJson.dump(2) << '\n';

                    throw;
                }
            }

            data.objects.push_back(std::move(projectObjData));
        }

        return data;
    }
} // namespace lapCore
