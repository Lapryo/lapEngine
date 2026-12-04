#include "project/registration.hpp"

#include "project/project.hpp"

#include "json/structs.hpp"
#include "raylib.h"

void
lapCore::RegisterRaylib()
{
    // JSON
    Middleman::Register<Camera2D>("rl-camera-2d");
    Middleman::Register<Vector2>("rl-vector2");
    Middleman::reverseLookup["rl-std::vector2"] = GetTypeID<Vector2>();
    Middleman::Register<Color>("rl-color");
    Middleman::Register<Rectangle>("rl-rectangle");

#if LAP_INCLUDE_YAML
    // YAML
    Middleman::Register<Camera2D, fkyaml::node>("rl-camera-2d");
    Middleman::Register<Vector2, fkyaml::node>("rl-vector2");
    Middleman::Register<Color, fkyaml::node>("rl-color");
    Middleman::Register<Rectangle, fkyaml::node>("rl-rectangle");
#endif
}
