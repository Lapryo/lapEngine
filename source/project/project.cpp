
#include "project/deserializer.hpp"
#include "project/unpacker.hpp"
#include "json/unpacker.hpp"

#include "project/registration.hpp"
#include "eutil.hpp"
#include <fstream>
#include <stdexcept>
#include <chrono>
#include <system_error>

namespace lapCore
{
    Project
    LoadProject(const std::filesystem::path& path)
    {
        // First we must register the default structs
        if (!defaultStructsRegistered)
            defaultStructsRegistered = RegisterDefaultStructs();

        // Then we unpack the entire project directory
        json projectJson = UnpackMultidirectoryProject(path);
        // Then make it
        return MakeProject(projectJson);
    }

    void
    ExportProjectJSON(const std::filesystem::path& input,
                      const std::filesystem::path& output)
    {
        const auto source = ResolveProjectPath(input);
        const auto destination = ResolveProjectPath(output);
        if (destination.extension() != ".json")
            throw std::runtime_error(
                "Project export requires a .json output path");

        if (source == destination ||
            (std::filesystem::exists(source) &&
             std::filesystem::exists(destination) &&
             std::filesystem::equivalent(source, destination)))
            throw std::runtime_error("Cannot export over the source project: " +
                                     source.string());

        // Do not call MakeProject: exporting must preserve custom elements,
        // unknown fields and prefab definitions, even if they are unregistered.
        const auto text = UnpackMultidirectoryProject(source).dump(4);
        const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path tempDir;
        for (int attempt = 0; attempt < 100; ++attempt) {
            auto candidate = destination.parent_path() / (".lap-export-" + std::to_string(seed) + "-" + std::to_string(attempt));
            if (std::filesystem::create_directory(candidate)) { tempDir = candidate; break; }
        }
        if (tempDir.empty()) throw std::runtime_error("Cannot allocate temporary export directory");
        struct Cleanup { std::filesystem::path dir; ~Cleanup(){std::error_code ec; std::filesystem::remove_all(dir, ec);} } cleanup{tempDir};
        auto temp = tempDir / "project.json";
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file)
            throw std::runtime_error("Cannot write project JSON: " +
                                     destination.string());
        file << text << '\n';
        file.close();
        if (!file)
            throw std::runtime_error("Failed writing project JSON: " +
                                     destination.string());
        std::filesystem::rename(temp, destination);
    }

    bool
    RegisterDefaultStructs()
    {
        RegisterElements();
        RegisterEUTIL();
        RegisterRaylib();
#if LAP_USE_BOX2D
        RegisterBox2D();
#endif

        return true;
    }

    ProjectObjectData::ProjectObjectData(const ProjectObjectData& other)
        : name(other.name), parent(other.parent), index(other.index)
    {
        elements.reserve(other.elements.size());
        for (const auto& element : other.elements)
        {
            elements.push_back(element ? element->Clone() : nullptr);
        }
    }

    ProjectObjectData&
    ProjectObjectData::operator=(const ProjectObjectData& other)
    {
        if (this == &other)
            return *this;

        // Clone before modifying this object (clone failures are harmless).
        std::vector<ElementDataPtr> clonedElements;
        clonedElements.reserve(other.elements.size());
        for (const auto& element : other.elements)
            clonedElements.push_back(element ? element->Clone() : nullptr);

        name = other.name;
        parent = other.parent;
        index = other.index;
        object.reset();
        elements = std::move(clonedElements);
        return *this;
    }
} // namespace lapCore
