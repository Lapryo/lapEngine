#include "systems/script_sys.hpp"
#include "elements.hpp"
#include "event.hpp"
#include "scene.hpp"

namespace lapCore::SYSTEMS
{
    void ScriptSystem::Update(float deltaTime)
    {
        auto view = scene->objects.view<ELEMENTS::Script>();
        std::vector<Object> entities;
        for (auto entity : view) entities.push_back(entity);
        for (auto entity : entities) {
            auto* script = scene->FindElement<ELEMENTS::Script>(entity);
            if (!script || !script->active) continue;
            if (!script->initiated) {
                auto functions = script->onCreateFunctions;
                script->initiated = true;
                for (auto func : functions) {
                    script = scene->FindElement<ELEMENTS::Script>(entity);
                    if (!script || !script->active) break;
                    EventRegistry::Fire(scene, func);
                }
            }
            script = scene->FindElement<ELEMENTS::Script>(entity);
            if (!script || !script->active) continue;
            auto functions = script->onUpdateFunctions;
            for (auto func : functions) {
                script = scene->FindElement<ELEMENTS::Script>(entity);
                if (!script || !script->active) break;
                EventRegistry::Fire(scene, func, deltaTime);
            }
        }
    }
    void ScriptSystem::OnDestroyObject(Object entity)
    {
        auto* script = scene->FindElement<ELEMENTS::Script>(entity);
        if (!script || !script->initiated) return;
        auto functions = script->onDestroyFunctions;
        script->initiated = false;
        for (auto func : functions) {
            try { EventRegistry::Fire(scene, func); }
            catch (const std::exception& error) { std::cerr << "Script destruction callback failed: " << error.what() << '\n'; }
            catch (...) { std::cerr << "Script destruction callback failed\n"; }
        }
    }
    void ScriptSystem::OnDestroy()
    {
        auto view = scene->objects.view<ELEMENTS::Script>();
        std::vector<Object> entities;
        for (auto entity : view) entities.push_back(entity);
        for (auto entity : entities) OnDestroyObject(entity);
    }
}
