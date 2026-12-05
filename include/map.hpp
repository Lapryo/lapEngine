#pragma once

#include "types.hpp"

#include <map>
#include <string>
#include <vector>
#include <utility>
#include <entt/entt.hpp>
#include <raylib.h>

namespace lapCore
{
    struct ResourceManager;
    struct Scene;

    struct Tileset
    {
        entt::id_type textureID = 0;
        unsigned int columns = 0, count = 0;
        std::map<unsigned int, std::string> types = {};

        void
        LoadFromTSJ(const std::string& filePath);
        void
        Unload();
    };

    struct Map
    {
        using TileProperties = std::map<std::string, std::string>;

        struct Tile
        {
            unsigned int tileset = 0, id = 0;
            Rectangle rect = {0, 0, 0, 0};
            bool flipX = false, flipY = false, flipD = false, isObject = false;
            TileProperties properties = {};
            float opacity = 1.f;
        };

        struct TilesetInfo
        {
            unsigned int firstGID = 0, count = 0;
            entt::id_type id = 0;
            std::map<unsigned int, std::string> types;
        };

        struct MapObjectData
        {
            // Object information for scene
            Object object;

            // Map information
            bool isTileObject;
            Map::TileProperties properties;

            // Position information (in-world)
            Vector2 position;
            float rotation;

            // Visuals
            entt::id_type textureID;
            Color tint;
            Rectangle sourceRect, destRect;

            int zLayer, ySort;
        };

        Vector2 size = {0, 0}, tileSize = {0, 0};

        using TileLayer = std::pair<std::string, std::vector<Tile>>;
        std::map<unsigned int, TileLayer> layers;

        //         LAYER ID     TILESET INFO
        std::map<unsigned int, TilesetInfo> tilesets;

        //.        LAYER ID      OBJECT ID
        std::map<unsigned int, entt::id_type> objects; // Legacy last object ID per layer.
        std::map<unsigned int, std::vector<Object>> objectIDsByLayer; // All generated entity handles.

        void
        LoadFromTMJ(ResourceManager* resources, const std::string& filePath);
        std::vector<MapObjectData>
        LoadObjects(Scene* scene);

        void
        Unload();
    };
} // namespace lapCore
