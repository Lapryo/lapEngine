#pragma once
#include <lap/config.hpp>
#if LAP_INCLUDE_YAML
#include "json/value.hpp"
#include <filesystem>

namespace lapCore::mmYAML
{
    // Both formats use the same typed Middleman value. No second registry.
    json ToJSON(std::string_view text);
    std::string FromJSON(const json& value);
    [[nodiscard]] json LoadJSON(const std::filesystem::path& input);
    void ExportJSON(const std::filesystem::path& input, const std::filesystem::path& output);
}
#endif
