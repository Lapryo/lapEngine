#include "yaml/conversion.hpp"

#include <fstream>

namespace lapCore::mmYAML
{
    nlohmann::json
    LoadJSON(const std::filesystem::path& input)
    {
        std::ifstream source(input, std::ios::binary);
        if (!source)
            throw std::runtime_error("Cannot read YAML: " + input.string());

        try
        {
            auto documents = fkyaml::node::deserialize_docs(source);
            if (documents.size() != 1)
                throw std::runtime_error("Expected exactly one YAML document");

            return ToJSON(documents.front());
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error("Invalid YAML in '" + input.string() +
                                     "': " + error.what());
        }
    }

    void
    ExportJSON(const std::filesystem::path& input,
               const std::filesystem::path& output)
    {
        if (std::filesystem::exists(output) &&
            std::filesystem::equivalent(input, output))
            throw std::runtime_error("Cannot overwrite source YAML: " +
                                     input.string());

        // Parse and serialize before opening the destination.
        const auto text = LoadJSON(input).dump(4);
        std::ofstream destination(output, std::ios::binary | std::ios::trunc);
        if (!destination)
            throw std::runtime_error("Cannot write JSON: " + output.string());

        destination << text << '\n';
        destination.close();
        if (!destination)
            throw std::runtime_error("Failed writing JSON: " + output.string());
    }
} // namespace lapCore::mmYAML
