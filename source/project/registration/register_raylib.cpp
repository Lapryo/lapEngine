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
    Middleman::Register<Color>("rl-color");
    Middleman::Register<Rectangle>("rl-rectangle");
}
