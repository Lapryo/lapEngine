#pragma once

#include <nlohmann/json.hpp>
#include <filesystem>

namespace lapCore
{
    using json = nlohmann::json;

    // Helper tools
    bool
    jsonContains(const json& j, const std::string& key, bool allowNull = false);
    bool
    jsonContainsArray(const json& j, const std::string& key,
                      bool allowEmpty = false);
    bool
    jsonContainsObject(const json& j, const std::string& key,
                       bool allowEmpty = false);
    bool
    jsonContainsString(const json& j, const std::string& key,
                       bool allowEmpty = false);

    json
    UnpackFile(const std::filesystem::path& jsonFilePath);

    // Replacement functions
    bool
    wantsReplacement(const json& j);
    std::string
    GetReplacementValue(const json& j, const std::string& key);
    std::string
    GetReplacementValue(const json& j);

    json
    ReplaceWithFile(json& j, const std::filesystem::path& filePath);
    json
    ReplaceKeyValueWithFile(json& j, const std::string& key,
                            const std::filesystem::path& filePath);
} // namespace lapCore