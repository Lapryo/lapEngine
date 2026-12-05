#include "json/unpacker.hpp"
#include "eutil.hpp"
#include "yaml/conversion.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <cstring>

namespace lapCore
{
    const char* REPLACEMENT_KEYWORD = "file@";

    bool
    jsonContains(const json& j, const std::string& key, bool allowNull)
    {
        if (allowNull)
            return j.contains(key);
        return j.contains(key) && !j[key].is_null();
    }

    bool
    jsonContainsArray(const json& j, const std::string& key, bool allowEmpty)
    {
        if (allowEmpty)
            return jsonContains(j, key, true) && j[key].is_array();
        return jsonContainsArray(j, key, true) && !j[key].empty();
    }

    bool
    jsonContainsObject(const json& j, const std::string& key, bool allowEmpty)
    {
        if (allowEmpty)
            return jsonContains(j, key, true) && j[key].is_object();
        return jsonContainsObject(j, key, true) && !j[key].empty();
    }

    bool
    jsonContainsString(const json& j, const std::string& key, bool allowEmpty)
    {
        if (allowEmpty)
            return jsonContains(j, key, true) && j[key].is_string();
        return jsonContainsString(j, key, true) && !j[key].empty();
    }

    std::filesystem::path
    ResolveProjectPath(const std::filesystem::path& path)
    {
        if (path.is_relative())
            return (std::filesystem::path(GetApplicationDirectory()) / path)
                .lexically_normal();

        return path.lexically_normal();
    }

    json
    UnpackFile(const std::filesystem::path& path)
    {
        const auto resolvedPath = ResolveProjectPath(path);
        auto extension = resolvedPath.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char ch)
                       { return static_cast<char>(std::tolower(ch)); });

        if (extension == ".yaml" || extension == ".yml")
        {
#if LAP_INCLUDE_YAML
            return mmYAML::LoadJSON(resolvedPath);
#else
            throw std::runtime_error(
                "YAML support disabled (enable LAP_INCLUDE_YAML): " +
                resolvedPath.string());
#endif
        }

        std::ifstream file(resolvedPath, std::ios::binary);
        if (!file)
        {
            EUTIL::dbgln("UnpackFile: Failed to read file: " +
                             resolvedPath.string(),
                         ETYPES::LogType::ERROR);
            return nullptr;
        }

        try
        {
            return json::parse(file);
        }
        catch (const json::exception& error)
        {
            throw std::runtime_error("Invalid JSON in '" +
                                     resolvedPath.string() +
                                     "': " + error.what());
        }
    }

    bool
    wantsReplacement(const json& j)
    {
        if (j.is_string())
        {
            if (j.get<std::string>().substr(
                    0, std::strlen(REPLACEMENT_KEYWORD)) == REPLACEMENT_KEYWORD)
                return true;
        }

        return false;
    }

    std::string
    GetReplacementValue(const json& j, const std::string& key)
    {
        // Get the characters after the replacement keyword
        return j[key].get<std::string>().substr(
            std::strlen(REPLACEMENT_KEYWORD));
    }

    std::string
    GetReplacementValue(const json& j)
    {
        // Get the characters after the replacement keyword
        return j.get<std::string>().substr(std::strlen(REPLACEMENT_KEYWORD));
    }

    json
    ReplaceWithFile(json& j, const std::filesystem::path& filePath)
    {
        if (wantsReplacement(j))
        {
            auto relativePath = GetReplacementValue(j);
            auto path = filePath.parent_path() / relativePath;

            j = UnpackFile(path);
            return j;
        }

        return json();
    }

    json
    ReplaceKeyValueWithFile(json& j, const std::string& key,
                            const std::filesystem::path& filePath)
    {
        if (jsonContains(j, key) && wantsReplacement(j[key]))
        {
            auto relativePath = GetReplacementValue(j, key);
            auto path = filePath.parent_path() / relativePath;

            auto replacementJson = UnpackFile(path);
            if (!replacementJson.is_null())
            {
                j[key] = replacementJson;
                return replacementJson;
            }
        }

        return json();
    }

    json
    ReplaceElementsWithFiles(json& jsonArray,
                             const std::filesystem::path& filePath)
    {
        for (auto& element : jsonArray)
        {
            if (wantsReplacement(element))
            {
                ReplaceWithFile(element, filePath);
            }
        }

        return jsonArray;
    }

} // namespace lapCore
