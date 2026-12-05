#pragma once

#include "types.hpp"

#include "json/value.hpp"
#if LAP_USE_BOX2D
#include <box2d/box2d.h>
#endif
#include <cereal/archives/binary.hpp>
#include <cereal/types/vector.hpp>

#include <entt/entt.hpp>

#include <string>
#include <filesystem>
#include <map>
#include <climits>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <unordered_map>
#include <fstream>

#include "etypes.hpp"

namespace lapCore
{

    inline std::unordered_map<entt::id_type, std::string> hashRegistry;

    inline entt::hashed_string
    HASH(const char* name)
    {
        entt::hashed_string hash{name};

        hashRegistry.try_emplace(hash.value(), name);

        return hash;
    }

    inline entt::id_type
    HASH_ID(const char* name)
    {
        auto hash = HASH(name);
        return hash.value();
    }

    inline const std::string
    GET_FORMER_HASHED(entt::id_type id)
    {
        auto it = hashRegistry.find(id);
        if (it != hashRegistry.end())
            return it->second;
        return "";
    }

    static json
    SerializeEventID(entt::id_type id)
    {
        std::string name = GET_FORMER_HASHED(id);

        if (!name.empty())
            return name;

        return id;
    }

    static entt::id_type
    DeserializeEventID(const json& j)
    {
        if (j.is_number_unsigned())
            return j.get<entt::id_type>();

        if (j.is_string())
        {
            std::string name = j.get<std::string>();

            if (name.empty())
                return 0;

            return entt::hashed_string{name.c_str()}.value();
        }

        return 0;
    }

    namespace EUTIL
    {
        namespace Console
        {
            constexpr const char* _RESET = "\033[0m";
            constexpr const char* _RED = "\033[31m";
            constexpr const char* _GREEN = "\033[32m";
            constexpr const char* _YELLOW = "\033[33m";
            constexpr const char* _BLUE = "\033[34m";
            constexpr const char* _MAGENTA = "\033[35m";
            constexpr const char* _CYAN = "\033[36m";
            constexpr const char* _WHITE = "\033[37m";
        } // namespace Console

        std::string
        ReadFileToString(const std::filesystem::path& filePath,
                         bool withPrefix = true);
        void
        WriteStringToFile(const std::string& filePath, const std::string& data);

        lapCore::json
        ReadFileToJsonObject(const std::string& filePath,
                             bool withPrefix = true);

        bool
        IsPointInViewportSpace(::Vector2 point, ::Vector2 logicalResolution,
                               ::Camera2D* camera);
        bool
        IsRectangleInViewportSpace(Rectangle rect, ::Vector2 logicalResolution,
                                   ::Camera2D* camera);

        Rectangle
        GetCameraViewport(::Vector2 logicalResolution, ::Camera2D* camera);

        Vector2
        GetMouseInViewportSpace(::Vector2 logicalResolution);

        Rectangle
        UITransformToRect(ETYPES::UITransform transform,
                          ::Vector2 logicalResolution);
        Vector2
        FrameVectorToVec2(ETYPES::FrameVector vector,
                          ::Vector2 logicalResolution);

        inline float
        CalculatePan(Vector2 direction)
        {
            float angle = atan2f(direction.y, direction.x);
            return (cosf(angle) + 1.0f) * 0.5f;
        }

        inline bool
        isRenderableVisible(const ETYPES::Renderable& r)
        {
            return r.visible && r.inheritedVisible &&
                   (!r.inUIList || !r.inheritsUI || r.listVisible);
        }

        inline bool
        RectEquals(const Rectangle& a, const Rectangle& b)
        {
            return a.x == b.x && a.y == b.y && a.width == b.width &&
                   a.height == b.height;
        }

        void
        dbgln(const std::string& message,
              ETYPES::LogType type = ETYPES::LogType::INFO);
        void
        dbgln(const std::string& message, const char* colorCode,
              ETYPES::LogType type = ETYPES::LogType::INFO);

        template <typename T>
        void
        ShiftMap(std::map<unsigned int, T>& map, ETYPES::ShiftMode shiftMode,
                 unsigned int pos, const T& replacementValue, bool right = true)
        {
            std::vector<unsigned int> keys;

            if (right)
            {
                // Find the keys that need shifting.
                unsigned int expected = pos;

                for (auto it = map.lower_bound(pos); it != map.end(); ++it)
                {
                    if (shiftMode == ETYPES::ShiftMode::CLUMPING &&
                        it->first != expected)
                        break;

                    if (it->first == UINT_MAX)
                        throw std::overflow_error(
                            "Cannot shift beyond UINT_MAX");

                    keys.push_back(it->first);

                    if (shiftMode == ETYPES::ShiftMode::CLUMPING)
                        ++expected;
                }

                // Shift right, highest index first.
                for (auto it = keys.rbegin(); it != keys.rend(); ++it)
                {
                    auto node = map.extract(*it);
                    node.key() = *it + 1;
                    map.insert(std::move(node));
                }

                map.insert_or_assign(pos, replacementValue);
            }
            else
            {
                // Remove the element at pos.
                map.erase(pos);

                if (pos == UINT_MAX)
                    return;

                unsigned int expected = pos + 1;

                for (auto it = map.upper_bound(pos); it != map.end(); ++it)
                {
                    if (shiftMode == ETYPES::ShiftMode::CLUMPING &&
                        it->first != expected)
                        break;

                    keys.push_back(it->first);

                    if (shiftMode == ETYPES::ShiftMode::CLUMPING)
                        ++expected;
                }

                // Shift left, lowest index first.
                for (auto key : keys)
                {
                    auto node = map.extract(key);
                    node.key() = key - 1;
                    map.insert(std::move(node));
                }
            }
        }

        template <typename T>
        void
        BinarySerialize(const T& value, const std::string& filePath)
        {
            std::ofstream stream(GetApplicationDirectory() + filePath,
                                 std::ios::binary);

            dbgln("Saving to: " + filePath, ETYPES::LogType::INFO);
            dbgln("Stream open: " + std::to_string(stream.is_open()),
                  ETYPES::LogType::INFO);
            dbgln("Stream good: " + std::to_string(stream.good()),
                  ETYPES::LogType::INFO);

            if (!stream.is_open())
            {
                throw std::runtime_error("Could not open save file: " +
                                         filePath);
            }

            cereal::BinaryOutputArchive archive(stream);
            archive(value);
        }

        template <typename T>
        T
        BinaryDeserialize(const std::string& filePath)
        {
            T value;

            std::ifstream stream(GetApplicationDirectory() + filePath,
                                 std::ios::binary);

            if (!stream.is_open())
            {
                throw std::runtime_error(
                    "Failed to open file for binary deserialization");
            }

            cereal::BinaryInputArchive archive(stream);
            archive(value);

            return value;
        }

#if LAP_USE_BOX2D
        namespace Convert
        {
            namespace Vec2
            {
                inline b2Vec2
                box2d(Vector2 vec)
                {
                    return {vec.x, vec.y};
                }
                inline Vector2
                raylib(b2Vec2 vec)
                {
                    return {vec.x, vec.y};
                }
            } // namespace Vec2
        } // namespace Convert
#endif

    } // namespace EUTIL
} // namespace lapCore
