#include "core.hpp"
#include "project/unpacker.hpp"
#include "yaml/conversion.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using namespace lapCore;

namespace
{
    void
    Require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    void
    Write(const fs::path& path, const std::string& content)
    {
        fs::create_directories(path.parent_path());
        std::ofstream stream(path, std::ios::binary);
        stream << content;
        stream.close();
        Require(bool(stream), "Failed to write fixture");
    }

    template <typename F>
    void
    MustThrow(F action)
    {
        try
        {
            action();
        }
        catch (const std::exception&)
        {
            return;
        }
        throw std::runtime_error("Expected an error");
    }

    struct TempDirectory
    {
        fs::path path =
            fs::temp_directory_path() /
            ("lap-project-formats-" +
             std::to_string(
                 std::chrono::steady_clock::now().time_since_epoch().count()));

        TempDirectory()
        {
            fs::create_directory(path);
        }
        ~TempDirectory()
        {
            std::error_code error;
            fs::remove_all(path, error);
        }
    };
} // namespace

int
main(int argc, char** argv)
{
    Require(argc == 2, "Missing examples directory argument");
    const fs::path examples(argv[1]);
    TempDirectory temporary;
    const auto& root = temporary.path;
    const auto output = root / "export" / "project.json";
    fs::create_directory(output.parent_path());

    // Also test the export and load APIs when YAML is disabled.
    Write(
        root / "project.json",
        R"({"name":"Formats","scenes":[{"name":"main","objects":[{"name":"camera","elements":[{"type":"rl-camera-2d","data":{"offset":[320,240],"target":[0,0],"rotation":0.0,"zoom":1.0}}]}]}]})");
    const auto expected = UnpackMultidirectoryProject(root / "project.json");
    ExportProjectJSON(root / "project.json", output);
    Require(UnpackMultidirectoryProject(output) == expected,
            "JSON export mismatch");
    MustThrow(
        [&]
        { ExportProjectJSON(root / "project.json", root / "project.json"); });

    Write(root / "project.yaml", "name: Formats\nscenes: [file@main.yml]\n");
#if LAP_INCLUDE_YAML
    // Mixed extensions: YAML entry -> YML scene -> JSON collection -> YAML
    // object.
    Write(root / "scenes/def/main.yml",
          "name: main\nobjects: file@objects.json\n");
    Write(root / "scenes/def/main/objects.json", R"(["file@camera.YAML"])");
    Write(root / "scenes/def/main/objects/def/camera.YAML", R"(name: camera
elements:
  - type: rl-camera-2d
    data:
      offset: [320, 240]
      target: [0, 0]
      rotation: 0.0
      zoom: 1.0
)");
    Require(UnpackMultidirectoryProject(root / "project.yaml") == expected,
            "Mixed-format project mismatch");
    auto project = LoadProject(root / "project.yaml");
    Require(project.scenes.size() == 1 && project.scenes[0].objects.size() == 1,
            "YAML project deserialization mismatch");
    const auto& object = project.scenes[0].objects[0];
    Require(object.name == "camera" && object.elements.size() == 1,
            "YAML camera element missing");
    const auto* camera =
        static_cast<const Camera2D*>(object.elements[0]->GetRawData());
    Require(camera->offset.x == 320 && camera->offset.y == 240 &&
                camera->zoom == 1,
            "YAML camera values mismatch");
    ExportProjectJSON(root / "project.yaml", output);
    Require(UnpackMultidirectoryProject(output) == expected,
            "YAML project export mismatch");
    Require(LoadProject(output).scenes[0].objects[0].name == "camera",
            "Exported project could not be loaded");

    // Verify full existing projects, including prefab children and custom
    // elements.
    for (const auto* example : {"player_with_physics", "prefab_children"})
    {
        const auto path = examples / example / "assets/project";
        const auto yamlProject =
            UnpackMultidirectoryProject(path / "project.yaml");
        if (fs::is_regular_file(path / "project.json"))
            Require(UnpackMultidirectoryProject(path / "project.json") == yamlProject,
                    "Example project format mismatch");
        ExportProjectJSON(path / "project.yaml", output);
        Require(UnpackMultidirectoryProject(output) == yamlProject,
                "Example export mismatch");
    }
    Write(root / "values.yml", "text: 'true'\nflag: true\nempty: ''\nnumber: "
                               "-1\nfloat: 1.5\nnull-value: null\n");
    const auto values = mmYAML::LoadJSON(root / "values.yml");
    Require(values == json({{"text", "true"},
                            {"flag", true},
                            {"empty", ""},
                            {"number", -1},
                            {"float", 1.5},
                            {"null-value", nullptr}}),
            "YAML scalar types mismatch");
    mmYAML::ExportJSON(root / "values.yml", root / "values.json");
    Require(UnpackFile(root / "values.json") == values,
            "Single document export mismatch");
    Write(root / "multi.yaml", "---\nname: first\n---\nname: second\n");
    MustThrow([&] { UnpackFile(root / "multi.yaml"); });
    Write(root / "invalid.yaml", "[not closed\n");
    const auto previous = UnpackFile(output);
    MustThrow([&] { ExportProjectJSON(root / "invalid.yaml", output); });
    Require(UnpackFile(output) == previous,
            "Parse error overwrote exported file");
    Write(root / "invalid.yaml", "1: value\n");
    MustThrow([&] { UnpackFile(root / "invalid.yaml"); });
    Write(root / "invalid.yaml", "- invalid-root\n");
    MustThrow([&] { LoadProject(root / "invalid.yaml"); });
    Write(root / "invalid.yaml", "scenes: [file@missing.yaml]\n");
    MustThrow([&] { ExportProjectJSON(root / "invalid.yaml", output); });
#else
    MustThrow([&] { LoadProject(root / "project.yaml"); });
#endif
}
