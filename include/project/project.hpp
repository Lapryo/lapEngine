#pragma once

#include "types.hpp"

#include "json/value.hpp"
#include <raylib.h>
#include <entt/entt.hpp>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lapCore
{

    inline bool defaultStructsRegistered = false;
    bool
    RegisterDefaultStructs();

    struct ProjectAssetData
    {
        std::string name, type;
        std::filesystem::path path;

        std::unordered_map<std::string, std::string> data;
    };

    struct ProjectSystemData
    {
        std::string type;
        int order = 0;
    };

    struct IProjectElementData
    {
        virtual ~IProjectElementData() = default;

        virtual entt::id_type
        GetTypeID() const = 0;
        virtual std::string
        GetTypeName() const = 0;

        virtual void*
        GetRawData() = 0;
        virtual const void*
        GetRawData() const = 0;

        virtual std::unique_ptr<IProjectElementData>
        Clone() const = 0;

        json sourceJson;
    };

    template <typename T> struct ProjectElementData : IProjectElementData
    {
        std::string type;
        T data;

        entt::id_type
        GetTypeID() const override
        {
            return entt::type_hash<T>::value();
        }

        std::string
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

        std::unique_ptr<IProjectElementData>
        Clone() const override
        {
            return std::make_unique<ProjectElementData<T>>(*this);
        }
    };

    struct ProjectObjectData
    {
        std::optional<Object> object = std::nullopt;
        std::string name, parent;
        int index = -1;

        std::vector<std::unique_ptr<IProjectElementData>> elements;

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
        std::string prefabName;
        ProjectObjectData objectData;

        std::vector<ProjectInstancedPrefabData> children;
    };

    struct ProjectSceneData
    {
        std::string name;
        std::vector<ProjectSystemData> systems;
        std::vector<ProjectObjectData> objects;

        std::vector<ProjectInstancedPrefabData> instancedPrefabs;

        Color backgroundColor = WHITE;
    };

    struct Project
    {
        std::string name, version;
        std::filesystem::path path;

        std::vector<ProjectAssetData> assets;
        std::vector<ProjectSceneData> scenes;
        std::vector<ProjectObjectData> prefabs;
    };

    // Load either JSON or YAML (when LAP_INCLUDE_YAML is enabled).
    Project
    LoadProject(const std::filesystem::path& path);

    // Export an unpacked project, preserving the schema, prefab definitions
    // and custom elements. Relative paths use the application directory.
    void
    ExportProjectJSON(const std::filesystem::path& input,
                      const std::filesystem::path& output);
} // namespace lapCore
