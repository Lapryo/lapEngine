#include "app.hpp"
#include "scene.hpp"

#include <iostream>

#ifdef LAP_DEBUG
#include <imgui.h>
#include <rlImGui.h>
#endif

namespace lapCore
{
    App::App(Project& project) : world(this, project) {}

    void
    ResetLogLevel(ETYPES::DebugLevel level)
    {
        switch (level)
        {
        case ETYPES::DebugLevel::NONE:
            SetTraceLogLevel(7);
            break;
        case ETYPES::DebugLevel::LOW:
            SetTraceLogLevel(5);
            break;
        case ETYPES::DebugLevel::MEDIUM:
            SetTraceLogLevel(4);
            break;
        case ETYPES::DebugLevel::HIGH:
            SetTraceLogLevel(0);
            break;
        }
    }

    void
    App::Run()
    {
        ResetLogLevel(ETYPES::DefaultDebugLevel);

        if (state != AppState::DEAD) // If the app is not dead, and/or is
                                     // running, then do nothing
            return;

        if (!Init())
        {
            state = AppState::ERROR;
            std::cerr << "Error: App initialization failed!\n";
            Shutdown();
            return;
        }

        EUTIL::dbgln("Completed initialization.", ETYPES::LogType::INFO);
        state = AppState::RUNNING;

        while (state == AppState::RUNNING)
        {
            ResetLogLevel(ETYPES::DefaultDebugLevel);

            Update(GetFrameTime());
            if (world.switchingScene && world.pendingScene)
                world.SetScene(world.pendingScene);
        }
    }

    void
    App::Shutdown()
    {
        if (state == AppState::DEAD) // If the app is already dead, do nothing
            return;

        // World owns every loaded scene exactly once; mainScene is not an
        // owner.
        world.ClearScenes();
        delete world.prefabs;
        world.prefabs = nullptr;

        world.resources.ClearAll();

        UnloadRenderTexture(world.window.target);
        if (IsAudioDeviceReady())
            CloseAudioDevice();

#ifdef LAP_DEBUG
        rlImGuiShutdown();
#endif

        // shutdown window if it exists
        CloseWindow();

        state = AppState::DEAD;
    }

} // namespace lapCore
