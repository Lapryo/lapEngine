#pragma once

#include "types.hpp"

#include <nlohmann/json.hpp>
#if LAP_INCLUDE_YAML
#include <fkYAML/node.hpp>
#include "yaml/conversion.hpp"
#endif
#include <entt/entt.hpp>

#include "project/project.hpp"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace lapCore
{
    struct ResourceManager;

    struct IProjectElementData;

    template <typename T> struct ProjectElementData;

    struct SerializeContext
    {
        ResourceManager* resources = nullptr;
        std::string objectName = "";
    };

    template <typename T>
    constexpr entt::id_type
    GetTypeID()
    {
        return entt::type_hash<T>::value();
    }

    namespace mmJSON
    {
        template <typename T> struct Serializer
        {
            static json
            to_json(const T&, SerializeContext* = nullptr);

            static void
            from_json(T&, const json&);
        };

        inline void
        Merge(json& base, const json& other)
        {
            for (auto it = other.begin(); it != other.end(); ++it)
            {
                const auto& key = it.key();

                if (base.contains(key) && base[key].is_object() &&
                    it.value().is_object())
                {
                    Merge(base[key], it.value());
                }
                else
                {
                    base[key] = it.value();
                }
            }
        }
    } // namespace mmJSON

#if LAP_INCLUDE_YAML
    namespace mmYAML
    {
        template <typename T> struct Serializer
        {
            static fkyaml::node
            to_json(const T& value, SerializeContext* ctx = nullptr)
            {
                return FromJSON(mmJSON::Serializer<T>::to_json(value, ctx));
            }

            static void
            from_json(T& value, const fkyaml::node& node)
            {
                mmJSON::Serializer<T>::from_json(value, ToJSON(node));
            }
        };

        inline void
        Merge(fkyaml::node& base, const fkyaml::node& other)
        {
            auto result = ToJSON(base);
            mmJSON::Merge(result, ToJSON(other));
            base = FromJSON(result);
        }
    } // namespace mmYAML
#endif

    template <typename Format, typename T> struct MiddlemanSerializer;

    // Adapter for JSON serializers
    template <typename T> struct MiddlemanSerializer<json, T>
    {
        static json
        Serialize(const T& data, SerializeContext* ctx)
        {
            return mmJSON::Serializer<T>::to_json(data, ctx);
        }

        static void
        Deserialize(T& data, const json& j)
        {
            mmJSON::Serializer<T>::from_json(data, j);
        }
    };

#if LAP_INCLUDE_YAML
    template <typename T> struct MiddlemanSerializer<fkyaml::node, T>
    {
        static fkyaml::node
        Serialize(const T& data, SerializeContext* ctx)
        {
            return mmYAML::Serializer<T>::to_json(data, ctx);
        }

        static void
        Deserialize(T& data, const fkyaml::node& j)
        {
            mmYAML::Serializer<T>::from_json(data, j);
        }
    };

#endif

    template <typename Format = json> struct MiddlemanEntry
    {
        std::string name;

        std::function<Format(const void*, SerializeContext*)> serialize;
        std::function<void(void*, const Format&)> deserialize;

        std::function<void(entt::registry&, Object, void*)> emplace;
        std::function<void(entt::registry&, Object)> erase;
        std::function<void(void*, const void*)> copy;

        std::function<std::unique_ptr<IProjectElementData>(const Format&,
                                                      const std::string&)>
            create_project_data;

        std::function<Format(const IProjectElementData*, SerializeContext*)>
            serialize_project_data;
    };

    class Middleman
    {
    public:
        Middleman() = delete;

        template <typename Format = json>
        inline static std::unordered_map<entt::id_type, MiddlemanEntry<Format>>
            registry;

        inline static std::unordered_map<std::string, entt::id_type>
            reverseLookup;

        template <typename T, typename Format = json>
        static void
        Register(const std::string& name)
        {
            using Serializer = MiddlemanSerializer<Format, T>;

            const entt::id_type id = GetTypeID<T>();

            reverseLookup[name] = id;

            registry<Format>[id] = MiddlemanEntry<Format>{
                name,

                [](const void* ptr, SerializeContext* ctx) -> Format
                {
                    return Serializer::Serialize(*static_cast<const T*>(ptr),
                                                 ctx);
                },

                [](void* ptr, const Format& data)
                { Serializer::Deserialize(*static_cast<T*>(ptr), data); },

                [](entt::registry& reg, Object obj, void* data)
                { reg.emplace<T>(obj, *static_cast<T*>(data)); },

                [](entt::registry& reg, Object obj) { reg.remove<T>(obj); },

                [](void* dst, const void* src)
                { *static_cast<T*>(dst) = *static_cast<const T*>(src); },

                [](const Format& data,
                   const std::string& typeName) -> std::unique_ptr<IProjectElementData>
                {
                    auto ptr = std::make_unique<ProjectElementData<T>>();

                    ptr->type = typeName;

                    Serializer::Deserialize(ptr->data, data);

                    return ptr;
                },

                [](const IProjectElementData* element,
                   SerializeContext* ctx) -> Format
                {
                    auto typed =
                        static_cast<const ProjectElementData<T>*>(element);

                    return Serializer::Serialize(typed->data, ctx);
                }};
        }

        template <typename Format = json>
        static MiddlemanEntry<Format>*
        TryGet(entt::id_type id)
        {
            auto it = registry<Format>.find(id);

            if (it == registry<Format>.end())
                return nullptr;

            return &it->second;
        }

        template <typename T, typename Format = json>
        static MiddlemanEntry<Format>*
        TryGet()
        {
            return TryGet<Format>(GetTypeID<T>());
        }

        template <typename Format = json>
        static MiddlemanEntry<Format>*
        TryGet(const std::string& name)
        {
            auto it = reverseLookup.find(name);

            if (it == reverseLookup.end())
                return nullptr;

            return TryGet<Format>(it->second);
        }
    };
} // namespace lapCore
