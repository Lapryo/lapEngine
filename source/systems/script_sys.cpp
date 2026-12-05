#include "systems/script_sys.hpp"
#include "elements.hpp"
#include "event.hpp"
#include "scene.hpp"

namespace lapCore::SYSTEMS
{
    void
    ScriptSystem::Update(float deltaTime)
    {
        auto view = scene->objects.view<ELEMENTS::Script>();

        for (auto [entity, script] : view.each())
        {
            if (!script.active)
                continue;

            if (!script.initiated)
            {
                for (const auto& func : script.onCreateFunctions)
                    EventRegistry::Fire(scene, func);
                script.initiated = true;
            }

            for (const auto& func : script.onUpdateFunctions)
                EventRegistry::Fire(scene, func, deltaTime);
        }
    }

    void
    ScriptSystem::OnDestroy()
    {
        auto view = scene->objects.view<ELEMENTS::Script>();
        for (auto [entity, script] : view.each())
        {
            if (!script.active)
                continue;

            for (const auto& func : script.onDestroyFunctions)
                EventRegistry::Fire(scene, func);
        }
    }
} // namespace lapCore::SYSTEMS
