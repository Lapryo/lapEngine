#pragma once

#include "core.hpp"

namespace PrefabChildren
{
    class Game : public App
    {
    public:
        Game(Project &project) : App(project) {}
        bool Init() override;
        void Update(float deltaTime) override;
    };
}