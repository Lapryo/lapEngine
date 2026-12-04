#pragma once

#include "core.hpp"

namespace PrefabChildren
{
    class Game : public lapCore::App
    {
    public:
        Game(lapCore::Project &project) : lapCore::App(project) {}
        bool Init() override;
        void Update(float deltaTime) override;
    };
}