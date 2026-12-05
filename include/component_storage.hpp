#pragma once
#include <entt/entt.hpp>
#include <unordered_map>

namespace lapCore::detail {
    using StorageFactory = void (*)(entt::registry&);
    inline std::unordered_map<entt::id_type, StorageFactory> storageFactories;
    template<class T> void RegisterComponentStorage() {
        storageFactories.try_emplace(entt::type_hash<T>::value(),
            [](entt::registry& registry) { (void)registry.storage<T>(); });
    }
}
