#pragma once

#include <nlohmann/json.hpp>
#include <filesystem>
#include <functional>
#include <string>

namespace lapCore
{
    using json = nlohmann::json;

    // Helpers
    std::filesystem::path
    GetGroupPath(const std::filesystem::path& replacementPath);
    std::filesystem::path
    UnpackGroupedFile(json& fileJson,
                      const std::filesystem::path& startingPath,
                      const std::string& category);
    std::filesystem::path
    GetDirectoryPath(json& fileJson, const std::filesystem::path& startingPath,
                     const std::string& category, const std::string& key);

    json
    UnpackArrayOrInline(
        const json& projectJson, const std::string& key,
        std::function<json(json&, std::filesystem::path, std::string)>
            unpackerFunction,
        std::filesystem::path startingPath, std::string optional);

    // Unpacking

    json
    UnpackAsset(json& assetJson, const std::filesystem::path& startingPath,
                const std::string& optional);
    json
    UnpackPrefab(json& prefabJson, const std::filesystem::path& startingPath,
                 const std::string& optional);

    json
    UnpackScene(json& sceneJson, const std::filesystem::path& startingPath,
                const std::string& optional);
    json
    UnpackSystem(json& systemJson, const std::filesystem::path& startingPath,
                 const std::string& optional);

    json
    UnpackObject(json& objectJson, const std::filesystem::path& startingPath,
                 const std::string& optional);
    json
    UnpackElement(json& elementJson, const std::filesystem::path& startingPath,
                  const std::string& optional);

    json
    UnpackInstancedPrefab(json& instancedPrefabJson,
                          const std::filesystem::path& startingPath,
                          const std::string& optional);
    json
    UnpackPrefabModification(json& prefabModificationJson,
                             const std::filesystem::path& startingPath,
                             const std::string& optional);
    json
    UnpackChildPrefab(json& childPrefabJson,
                      const std::filesystem::path& startingPath,
                      const std::string& optional);

    json
    UnpackMultidirectoryProject(const std::filesystem::path& projectFilePath);
} // namespace lapCore
