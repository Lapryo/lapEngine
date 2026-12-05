#include "core.hpp"
#include <stdexcept>
int
main()
{
    using namespace lapCore;
    RegisterDefaultStructs();
    const auto require = [](bool value)
    {
        if (!value)
            throw std::runtime_error("feature registration mismatch");
    };
    require((Middleman::TryGet("sound-point") != nullptr) ==
            bool(LAP_INCLUDE_ELEMENT_SOUND_POINT));
    require((Middleman::TryGet("physics-2d") != nullptr) ==
            bool(LAP_INCLUDE_ELEMENT_PHYSICS2D));
    require((Middleman::TryGet("sprite") != nullptr) ==
            bool(LAP_INCLUDE_ELEMENT_SPRITE));
    require((Middleman::TryGet("script") != nullptr) ==
            bool(LAP_INCLUDE_ELEMENT_SCRIPT));
    require(Middleman::TryGet("rl-camera-2d") != nullptr);
#if LAP_INCLUDE_YAML
    auto node = json::parse_yaml("name: camera\nindex: -1\n");
    require(node == json({{"name", "camera"}, {"index", -1}}));
#endif
    Scene scene(nullptr);
    auto object = scene.AddObject(HASH_ID("test"));
    require(object != entt::null);
    require(scene.FindFirstObject(HASH_ID("test")) == object);
    require(scene.RemoveObject(object));
}
