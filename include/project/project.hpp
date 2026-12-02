#pragma once

#include <nlohmann/json.hpp>
#include <raylib.h>
#include <entt/entt.hpp>
#include <filesystem>

namespace lapCore
{
    using Object = entity;
    using json = nlohmann::json;

    inline bool defaultStructsRegistered = false;
    bool
    RegisterDefaultStructs();

    struct ProjectAssetData
    {
        string name, type;
        filesystem::path path;

        unordered_map<string, string> data;
    };

    struct ProjectSystemData
    {
        string type;
        int order;
    };

    struct IProjectElementData
    {
        virtual ~IProjectElementData() = default;

        virtual id_type
        GetTypeID() const = 0;
        virtual string
        GetTypeName() const = 0;

        virtual void*
        GetRawData() = 0;
        virtual const void*
        GetRawData() const = 0;

        virtual unique_ptr<IProjectElementData>
        Clone() const = 0;

        json sourceJson;
    };

    template <typename T> struct ProjectElementData : IProjectElementData
    {
        string type;
        T data;

        id_type
        GetTypeID() const override
        {
            return type_hash<T>::value();
        }

        string
        GetTypeName() const override
        {
            return type;
        }

        void*
        GetRawData() override
        {
            return &data;
        }

        const void*
        GetRawData() const override
        {
            return &data;
        }

        unique_ptr<IProjectElementData>
        Clone() const override
        {
            return make_unique<ProjectElementData<T>>(*this);
        }
    };

    struct ProjectObjectData
    {
        optional<Object> object = nullopt;
        string name, parent;
        int index;

        std::vector<unique_ptr<IProjectElementData>> elements;

        ProjectObjectData() = default;

        ProjectObjectData(const ProjectObjectData& other);
        ProjectObjectData&
        operator=(const ProjectObjectData& other);

        ProjectObjectData(ProjectObjectData&&) = default;
        ProjectObjectData&
        operator=(ProjectObjectData&&) = default;
    };

    struct ProjectInstancedPrefabData
    {
        string prefabName;
        ProjectObjectData objectData;

        std::vector<ProjectInstancedPrefabData> children;
    };

    struct ProjectSceneData
    {
        string name;
        std::vector<ProjectSystemData> systems;
        std::vector<ProjectObjectData> objects;

        std::vector<ProjectInstancedPrefabData> instancedPrefabs;

        Color backgroundColor = WHITE;
    };

    struct Project
    {
        string name, version;
        filesystem::path path;

        std::vector<ProjectAssetData> assets;
        std::vector<ProjectSceneData> scenes;
        std::vector<ProjectObjectData> prefabs;
    };

    Project
    LoadProject(const filesystem::path& path);
} // namespace lapCore