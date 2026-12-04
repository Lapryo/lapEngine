#pragma once
#include <lap/config.hpp>
#if LAP_INCLUDE_YAML
#include <fkYAML/node.hpp>
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <filesystem>

namespace lapCore::mmYAML
{
    // Bound nesting (including cyclic aliases) and expansion to avoid runaway conversion.
    namespace detail
    {
        inline nlohmann::json
        ConvertNode(const fkyaml::node& node, std::size_t depth, std::size_t& remaining)
        {
            using json = nlohmann::json;
            if (depth > 256 || remaining == 0)
                throw std::runtime_error("YAML conversion nesting/expansion limit exceeded");
            --remaining;
            if (node.is_mapping())
            {
                auto result = json::object();
                for (auto it = node.begin(); it != node.end(); ++it)
                {
                    if (!it.key().is_string())
                        throw std::runtime_error("YAML mapping keys must be strings");
                    result[it.key().get_value<std::string>()] = ConvertNode(it.value(), depth + 1, remaining);
                }
                return result;
            }
            if (node.is_sequence())
            {
                auto result = json::array();
                for (const auto& child : node)
                    result.push_back(ConvertNode(child, depth + 1, remaining));
                return result;
            }
            if (node.is_null()) return nullptr;
            if (node.is_boolean()) return node.get_value<bool>();
            if (node.is_integer()) return node.get_value<std::int64_t>();
            if (node.is_float_number())
            {
                auto value = node.get_value<double>();
                if (!std::isfinite(value)) throw std::runtime_error("Non-finite YAML number");
                return value;
            }
            if (node.is_string()) return node.get_value<std::string>();
            throw std::runtime_error("Unsupported YAML node");
        }
    }
    inline nlohmann::json ToJSON(const fkyaml::node& node)
    {
        std::size_t remaining = 1000000;
        return detail::ConvertNode(node, 0, remaining);
    }
    // Read exactly one YAML document, returning a JSON-compatible value.
    // These paths are ordinary filesystem paths (relative to the working directory).
    [[nodiscard]] nlohmann::json
    LoadJSON(const std::filesystem::path& input);

    // Convert one document without expanding project file@ references.
    void
    ExportJSON(const std::filesystem::path& input,
               const std::filesystem::path& output);

    inline fkyaml::node FromJSON(const nlohmann::json& node)
    {
        return fkyaml::node::deserialize(node.dump());
    }
}
#endif
