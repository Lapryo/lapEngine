#include "project/unpacker.hpp"
#include "json/unpacker.hpp"
#include <stdexcept>
#include <optional>

namespace lapCore
{
    namespace {
        thread_local std::optional<std::filesystem::path> projectRoot;
        thread_local unsigned unpackDepth = 0;
        struct DepthGuard {
            DepthGuard() { if (unpackDepth >= 128) throw std::runtime_error("Project nesting exceeds maximum depth (128; possible cycle)"); ++unpackDepth; }
            ~DepthGuard() { --unpackDepth; }
        };
        std::filesystem::path CheckedPath(const std::filesystem::path& path) {
            auto resolved = std::filesystem::weakly_canonical(ResolveProjectPath(path));
            if (projectRoot) {
                auto rootIt = projectRoot->begin(), pathIt = resolved.begin();
                for (; rootIt != projectRoot->end(); ++rootIt, ++pathIt)
                    if (pathIt == resolved.end() || *rootIt != *pathIt)
                        throw std::runtime_error("Project reference outside project directory: " + resolved.string());
            }
            return resolved;
        }
        struct RootGuard {
            std::optional<std::filesystem::path> previous = projectRoot;
            explicit RootGuard(const std::filesystem::path& root) { projectRoot = std::filesystem::weakly_canonical(root); }
            ~RootGuard() { projectRoot = std::move(previous); }
        };
    }
    std::filesystem::path
    GetGroupPath(const std::filesystem::path& replacementPath)
    {
        auto groupPath = replacementPath.parent_path();
        if (groupPath.empty())
            return "def";

        return groupPath;
    }

    std::filesystem::path
    UnpackGroupedFile(json& fileJson, const std::filesystem::path& startingPath,
                      const std::string& category)
    {
        auto categoryPath = startingPath / category;
        std::filesystem::path groupPath = "def";

        if (wantsReplacement(fileJson))
        {
            std::filesystem::path replacementPath =
                GetReplacementValue(fileJson);

            groupPath = GetGroupPath(replacementPath);

            auto path = CheckedPath(categoryPath / groupPath / replacementPath.filename());

            fileJson = UnpackFile(path);
        }
        else if (fileJson.is_object() && fileJson.contains("group"))
        {
            groupPath = fileJson.at("group").get<std::string>();
        }

        if (!fileJson.is_object())
        {
            throw std::runtime_error(
                "UnpackGroupedFile: Expected a project mapping/object under: " +
                categoryPath.string());
        }

        if (groupPath.generic_string() != "def")
            fileJson["group"] = groupPath.generic_string();

        return CheckedPath(categoryPath / groupPath);
    }

    json
    UnpackArrayOrInline(
        const json& projectJson, const std::string& key,
        std::function<json(json&, std::filesystem::path, std::string)>
            unpackerFunction,
        std::filesystem::path startingPath, std::string optional)
    {
        DepthGuard depth;
        if (!jsonContains(projectJson, key))
            return json();

        json resultJson = projectJson.at(key);

        // A file@ reference for an entire collection is relative to the
        // file that references it (e.g. project.json -> prefabs.json).
        // This is different from a reference to ONE prefab definition.
        if (wantsReplacement(resultJson))
        {
            const std::filesystem::path replacementPath =
                GetReplacementValue(resultJson);
            const std::filesystem::path path = CheckedPath(startingPath / replacementPath);

            // Do NOT pass an unresolved collection reference to UnpackPrefab:
            // it would incorrectly look under prefabs/def/.
            if (!std::filesystem::is_regular_file(path))
            {
                throw std::runtime_error(
                    "UnpackArrayOrInline: Missing collection '" + key +
                    "' at: " + std::filesystem::absolute(path).string());
            }

            resultJson = UnpackFile(path);
            if (!resultJson.is_array() && !resultJson.is_object())
            {
                throw std::runtime_error(
                    "UnpackArrayOrInline: Collection '" + key +
                    "' must contain an array or object: " +
                    std::filesystem::absolute(path).string());
            }

            startingPath = path.parent_path();
        }

        if (resultJson.is_array())
        {
            for (auto& itemJson : resultJson)
                itemJson = unpackerFunction(itemJson, startingPath, optional);
        }
        else if (resultJson.is_object() || resultJson.is_string())
        {
            resultJson = unpackerFunction(resultJson, startingPath, optional);
        }

        return resultJson;
    }

    std::filesystem::path
    GetDirectoryPath(json& fileJson, const std::filesystem::path& startingPath,
                     const std::string& category, const std::string& key)
    {
        auto groupDirectory =
            UnpackGroupedFile(fileJson, startingPath, category);
        return CheckedPath(groupDirectory / fileJson.at(key).get<std::string>());
    }

    // Unpacking

    json
    UnpackAsset(json& assetJson, const std::filesystem::path& startingPath,
                const std::string& optional)
    {
        UnpackGroupedFile(assetJson, startingPath, "assets");
        return assetJson;
    }
    json
    UnpackSystem(json& systemJson, const std::filesystem::path& startingPath,
                 const std::string& optional)
    {
        UnpackGroupedFile(systemJson, startingPath, "systems");
        return systemJson;
    }
    json
    UnpackElement(json& elementJson, const std::filesystem::path& startingPath,
                  const std::string& optional)
    {
        UnpackGroupedFile(elementJson, startingPath, "elements");
        return elementJson;
    }

    json
    UnpackPrefab(json& prefabJson, const std::filesystem::path& startingPath,
                 const std::string& optional)
    {
        json elementsJson = UnpackArrayOrInline(
            prefabJson, "elements", UnpackElement,
            GetDirectoryPath(prefabJson, startingPath, "prefabs", "name"),
            optional);

        if (!elementsJson.is_null())
            prefabJson["elements"] = elementsJson;

        return prefabJson;
    }

    json
    UnpackScene(json& sceneJson, const std::filesystem::path& startingPath,
                const std::string& optional)
    {
        auto directoryPath =
            GetDirectoryPath(sceneJson, startingPath, "scenes", "name");

        json systemsJson = UnpackArrayOrInline(
            sceneJson, "systems", UnpackSystem, directoryPath, optional);
        if (!systemsJson.is_null())
            sceneJson["systems"] = systemsJson;

        json objectsJson = UnpackArrayOrInline(
            sceneJson, "objects", UnpackObject, directoryPath, optional);
        if (!objectsJson.is_null())
            sceneJson["objects"] = objectsJson;

        json instancedPrefabsJson =
            UnpackArrayOrInline(sceneJson, "prefabs", UnpackInstancedPrefab,
                                directoryPath, optional);
        if (!instancedPrefabsJson.is_null())
            sceneJson["prefabs"] = instancedPrefabsJson;

        return sceneJson;
    }

    json
    UnpackObject(json& objectJson, const std::filesystem::path& startingPath,
                 const std::string& optional)
    {
        json elementsJson = UnpackArrayOrInline(
            objectJson, "elements", UnpackElement,
            GetDirectoryPath(objectJson, startingPath, "objects", "name"),
            optional);
        if (!elementsJson.is_null())
            objectJson["elements"] = elementsJson;

        return objectJson;
    }

    // Resolve children overrides while preserving their *keys*.
    // Accepted form: {"childName": {...}, "otherChild": "exclude"}
    // External "file@..." collections may also contain that keyed object or
    // an array of child entries with a name/prefab field.
    json
    UnpackChildOverrides(const json& parentJson,
                         std::filesystem::path startingPath)
    {
        DepthGuard depth;
        if (!parentJson.is_object() || !parentJson.contains("children"))
            return json();

        json children = parentJson.at("children");
        if (wantsReplacement(children))
        {
            const std::filesystem::path path =
                CheckedPath(startingPath / GetReplacementValue(children));
            if (!std::filesystem::is_regular_file(path))
                throw std::runtime_error("Missing child override collection: " +
                                         path.string());
            children = UnpackFile(path);
            if (!children.is_object() && !children.is_array())
                throw std::runtime_error(
                    "Child overrides must contain a mapping or array: " +
                    path.string());
            startingPath = path.parent_path();
        }

        json result = json::object();

        if (children.is_object())
        {
            for (const auto& [childName, overrideJson] : children.items())
            {
                if (overrideJson == "exclude" || overrideJson == "default" ||
                    overrideJson.is_null())
                {
                    result[childName] =
                        overrideJson.is_null() ? json("default") : overrideJson;
                    continue;
                }

                json child = overrideJson;
                result[childName] =
                    UnpackChildPrefab(child, startingPath, childName);
            }
        }
        else if (children.is_array())
        {
            for (const auto& childEntry : children)
            {
                std::string childName;
                if (childEntry.is_object())
                    childName = childEntry.value(
                        "name", childEntry.value("prefab", ""));
                else if (wantsReplacement(childEntry))
                    childName =
                        std::filesystem::path(GetReplacementValue(childEntry))
                            .stem()
                            .string();

                else if (childEntry.is_string())
                {
                    // Bare child names in arrays mean "use the default".
                    childName = childEntry.get<std::string>();
                    result[childName] = "default";
                    continue;
                }

                if (childName.empty())
                    continue;

                json child = childEntry;
                result[childName] =
                    UnpackChildPrefab(child, startingPath, childName);
            }
        }

        return result;
    }

    json
    UnpackInstancedPrefab(json& instancedPrefabJson,
                          const std::filesystem::path& startingPath,
                          const std::string& optional)
    {
        const auto directoryPath = GetDirectoryPath(
            instancedPrefabJson, startingPath, "prefabs", "prefab");

        // "exclude" and "default" are markers, not JSON objects to unpack.
        if (instancedPrefabJson.contains("modifications") &&
            instancedPrefabJson.at("modifications") != "exclude" &&
            instancedPrefabJson.at("modifications") != "default")
        {
            json modificationsJson = UnpackArrayOrInline(
                instancedPrefabJson, "modifications", UnpackPrefabModification,
                directoryPath,
                instancedPrefabJson.at("prefab").get<std::string>());
            if (!modificationsJson.is_null())
                instancedPrefabJson["modifications"] =
                    std::move(modificationsJson);
        }

        // Preserve support for explicitly nested instance descriptors.
        if (instancedPrefabJson.contains("children"))
        {
            if (instancedPrefabJson.at("children").is_array())
            {
                json childrenJson = UnpackArrayOrInline(
                    instancedPrefabJson, "children", UnpackInstancedPrefab,
                    directoryPath, optional);
                if (!childrenJson.is_null())
                    instancedPrefabJson["children"] = std::move(childrenJson);
            }
            else
            {
                // Keyed children are modifications, not nested instance
                // descriptors with a required "prefab" property.
                json childrenJson =
                    UnpackChildOverrides(instancedPrefabJson, directoryPath);
                if (!childrenJson.is_null())
                    instancedPrefabJson["children"] = std::move(childrenJson);
            }
        }

        return instancedPrefabJson;
    }

    json
    UnpackPrefabModification(json& prefabModificationJson,
                             const std::filesystem::path& startingPath,
                             const std::string& optional)
    {
        auto groupDirectory = UnpackGroupedFile(prefabModificationJson,
                                                startingPath, "modifications");
        const auto directoryPath = CheckedPath(groupDirectory / optional);

        // Child overrides are keyed by the prefab child's name. Treating the
        // map as a single child loses those keys and fails on "exclude".
        json childrenJson =
            UnpackChildOverrides(prefabModificationJson, directoryPath);
        if (!childrenJson.is_null())
            prefabModificationJson["children"] = std::move(childrenJson);

        json elementsJson =
            UnpackArrayOrInline(prefabModificationJson, "elements",
                                UnpackElement, directoryPath, optional);
        if (!elementsJson.is_null())
            prefabModificationJson["elements"] = std::move(elementsJson);

        return prefabModificationJson;
    }

    json
    UnpackChildPrefab(json& childPrefabJson,
                      const std::filesystem::path& startingPath,
                      const std::string& optional)
    {
        // A child override can be a marker, an inline override object, or
        // a file reference to an override object.
        if (childPrefabJson == "exclude" || childPrefabJson == "default")
            return childPrefabJson;

        const auto groupDirectory =
            UnpackGroupedFile(childPrefabJson, startingPath, "children");
        const auto directoryPath = CheckedPath(groupDirectory / optional);

        // Some formats wrap the child override in "modifications".
        if (childPrefabJson.contains("modifications") &&
            childPrefabJson.at("modifications") != "exclude" &&
            childPrefabJson.at("modifications") != "default")
        {
            json nestedMods = UnpackArrayOrInline(
                childPrefabJson, "modifications", UnpackPrefabModification,
                directoryPath, optional);
            if (!nestedMods.is_null())
                childPrefabJson["modifications"] = std::move(nestedMods);
        }

        json elementsJson =
            UnpackArrayOrInline(childPrefabJson, "elements", UnpackElement,
                                directoryPath, optional);
        if (!elementsJson.is_null())
            childPrefabJson["elements"] = std::move(elementsJson);

        json childrenJson =
            UnpackChildOverrides(childPrefabJson, directoryPath);
        if (!childrenJson.is_null())
            childPrefabJson["children"] = std::move(childrenJson);

        return childPrefabJson;
    }

    json
    UnpackMultidirectoryProject(const std::filesystem::path& projectFilePath)
    {
        const auto resolvedPath = ResolveProjectPath(projectFilePath);
        json projectJson = UnpackFile(resolvedPath);
        if (!projectJson.is_object())
            throw std::runtime_error("Project must be a mapping/object: " +
                                     resolvedPath.string());

        // Collection files are relative to the entry project file, regardless
        // of whether that file is YAML or JSON.
        const auto rootPath = resolvedPath.parent_path();
        RootGuard rootGuard(rootPath);

        json assetsJson = UnpackArrayOrInline(projectJson, "assets",
                                              UnpackAsset, rootPath, "");
        if (!assetsJson.is_null())
            projectJson["assets"] = assetsJson;

        json prefabsJson = UnpackArrayOrInline(projectJson, "prefabs",
                                               UnpackPrefab, rootPath, "");
        if (!prefabsJson.is_null())
            projectJson["prefabs"] = prefabsJson;

        json scenesJson = UnpackArrayOrInline(projectJson, "scenes",
                                              UnpackScene, rootPath, "");
        if (!scenesJson.is_null())
            projectJson["scenes"] = scenesJson;

        return projectJson;
    }
} // namespace lapCore
