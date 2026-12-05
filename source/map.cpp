#include "map.hpp"

#include "eutil.hpp"
#include "resourcemanager.hpp"

#include "json/value.hpp"
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>

namespace lapCore
{

    void
    GetTileset(Map& map, const json& tilesetJson, const std::string& filePath,
               unsigned int tilesetIndex, ResourceManager* resources)
    {
        Map::TilesetInfo tileset;

        // tilesetJson will have a "source" field that points to the tileset
        std::string sourceFile = tilesetJson.value("source", "");
        if (!sourceFile.empty())
        {
            tileset.id = HASH_ID(sourceFile.c_str());
            tileset.firstGID = tilesetJson.value("firstgid", 0u);

            auto tilesetPtr = resources->tilesets.TryGet(tileset.id);
            if (tilesetPtr)
            {
                tileset.count = tilesetPtr->asset.count;
                tileset.types = tilesetPtr->asset.types;
            }
        }

        map.tilesets[tilesetIndex] = tileset;
    }

    void
    GetTilesets(Map& map, const json& mapJson, const std::string& filePath,
                ResourceManager* resources)
    {
        if (mapJson.contains("tilesets"))
        {
            int tilesetIndex = 0;
            for (const auto& tilesetJson : mapJson.at("tilesets"))
            {
                GetTileset(map, tilesetJson, filePath, tilesetIndex, resources);
                tilesetIndex++;
            }
        }
    }

    constexpr std::uint32_t FLIP_H = 0x80000000;
    constexpr std::uint32_t FLIP_V = 0x40000000;
    constexpr std::uint32_t FLIP_D = 0x20000000;
    constexpr std::uint32_t TILE_MASK = 0x1FFFFFFF;

    void
    GetTiles(Map& map, const json& layerDataJson, unsigned int layerID,
             std::string layerName)
    {
        Map::TileLayer tileLayer;
        tileLayer.first = layerName;

        for (unsigned int i = 0; i < layerDataJson.size(); i++)
        {
            std::uint32_t rawGID = layerDataJson.at(i).get<std::uint32_t>();

            bool flipX = rawGID & FLIP_H;
            bool flipY = rawGID & FLIP_V;
            bool flipD = rawGID & FLIP_D;
            std::uint32_t tileID = rawGID & TILE_MASK;

            if (tileID == 0)
                continue; // Skip empty tiles

            Map::Tile tile;
            tile.id = tileID;

            unsigned int mapWidth = static_cast<unsigned int>(map.size.x);
            tile.rect.x = (i % mapWidth) * map.tileSize.x;
            tile.rect.y = (i / mapWidth) * map.tileSize.y;

            tile.rect.width = map.tileSize.x;
            tile.rect.height = map.tileSize.y;

            tile.flipX = flipX;
            tile.flipY = flipY;
            tile.flipD = flipD;

            // Determine which tileset this tile belongs to
            for (const auto& [tilesetIndex, tileset] : map.tilesets)
            {
                if (tileID >= tileset.firstGID &&
                    tileID - tileset.firstGID < tileset.count)
                {
                    tile.tileset = tilesetIndex;
                    auto it = tileset.types.find(tileID - tileset.firstGID);
                    if (it != tileset.types.end())
                        tile.properties["type"] = it->second;

                    break;
                }
            }

            tileLayer.second.push_back(tile);
        }

        map.layers[layerID] = tileLayer;
    }

    void
    GetObjects(Map& map, const json& objectsJson, unsigned int layerID,
               std::string layerName)
    {
        Map::TileLayer tileLayer;
        tileLayer.first = layerName;

        for (const auto& objectJson : objectsJson)
        {
            Map::Tile tile;

            auto rawGID = objectJson.value("gid", 0u);
            tile.id = rawGID & TILE_MASK;
            tile.flipX = (rawGID & FLIP_H) != 0;
            tile.flipY = (rawGID & FLIP_V) != 0;
            tile.flipD = (rawGID & FLIP_D) != 0;
            tile.rect.x = objectJson.value("x", 0.f);
            tile.rect.y = objectJson.value("y", 0.f);
            tile.rect.width = objectJson.value("width", 0.f);
            tile.rect.height = objectJson.value("height", 0.f);

            if (tile.id != 0) tile.rect.y -= tile.rect.height;
            tile.opacity = objectJson.value("opacity", 1.f);
            tile.isObject = true;

            tile.properties["name"] = objectJson.value("name", "");
            tile.properties["type"] = objectJson.value("type", "");

            if (objectJson.contains("properties"))
            {
                for (const auto& propJson : objectJson.at("properties"))
                {
                    std::string propName = propJson.value("name", "");
                    if (propName == "")
                        continue;

                    const auto prop = propJson.value("value", json(""));
                    std::string propVal = prop.is_string() ? prop.get<std::string>() : prop.dump();
                    tile.properties[propName] = propVal;
                }
            }

            for (const auto& [tilesetIndex, tileset] : map.tilesets)
            {
                if (tile.id >= tileset.firstGID &&
                    tile.id - tileset.firstGID < tileset.count)
                {
                    tile.tileset = tilesetIndex;

                    auto it = tileset.types.find(tile.id - tileset.firstGID);
                    if (it != tileset.types.end())
                        tile.properties["type"] = it->second;
                    break;
                }
            }

            tileLayer.second.push_back(tile);
        }

        map.layers[layerID] = tileLayer;
    }

    void
    GetLayer(Map& map, const json& layerJson, unsigned int index)
    {
        std::string layerType = layerJson.value("type", "");
        std::string layerName = layerJson.value("name", "");

        if (layerType == "tilelayer")
        {
            const auto& data = layerJson.at("data");
            GetTiles(map, data, index, layerName);
        }
        else if (layerType == "objectgroup")
        {
            const auto& data = layerJson.at("objects");
            GetObjects(map, data, index, layerName);
        }
        else
            return;

        const auto opacity = layerJson.value("opacity", 1.f);
        if (!std::isfinite(opacity) || opacity < 0.f || opacity > 1.f)
            throw std::runtime_error("Invalid Tiled layer opacity");
        for (auto& tile : map.layers.at(index).second)
            tile.opacity = std::clamp(tile.opacity * opacity, 0.f, 1.f);
    }

    void
    GetLayers(Map& map, const json& mapJson)
    {
        if (mapJson.contains("layers"))
        {
            for (unsigned int i = 0; i < mapJson.at("layers").size(); i++)
                GetLayer(map, mapJson.at("layers").at(i), i);
        }
    }

    void
    Map::LoadFromTMJ(ResourceManager* resources, const std::string& filePath)
    {
        json mapJson = EUTIL::ReadFileToJsonObject(filePath, false);

        Map next;
        auto width = mapJson.value("width", 0u), height = mapJson.value("height", 0u);
        auto tw = mapJson.value("tilewidth", 0u), th = mapJson.value("tileheight", 0u);
        if (!width || !height || !tw || !th || width > (1u << 24) || height > (1u << 24) || !resources)
            throw std::runtime_error("Invalid Tiled map dimensions or resources");
        if (mapJson.value("infinite", false)) throw std::runtime_error("Infinite Tiled maps are unsupported");
        next.size = {static_cast<float>(width), static_cast<float>(height)};
        next.tileSize = {static_cast<float>(tw), static_cast<float>(th)};
        GetTilesets(next, mapJson, filePath, resources);
        GetLayers(next, mapJson);
        *this = std::move(next);
    }

    std::vector<Map::MapObjectData>
    Map::LoadObjects(Scene* scene)
    {
        if (!scene || !scene->world) throw std::invalid_argument("Map requires a scene with a world");
        std::vector<MapObjectData> mapObjects;
        objects.clear();
        objectIDsByLayer.clear();

        // Should i load it as children to the root? or should they be grouped
        // by objects?

        for (const auto& layer : layers)
        {
            for (const auto& tileData : layer.second.second)
            {
                MapObjectData data{};

                std::string tileName = "tile_" + std::to_string(layer.first) +
                                       "_" + std::to_string(tileData.id) + "_" +
                                       std::to_string(tileData.rect.x) + "_" +
                                       std::to_string(tileData.rect.y);

                auto tilesetInfo = tilesets.find(tileData.tileset);
                const AssetData<Tileset>* tileset = nullptr;
                if (tileData.id != 0) {
                    if (tilesetInfo == tilesets.end() || tileData.id < tilesetInfo->second.firstGID ||
                        tileData.id - tilesetInfo->second.firstGID >= tilesetInfo->second.count) continue;
                    tileset = scene->world->resources.tilesets.TryGet(tilesetInfo->second.id);
                    if (!tileset || !tileset->asset.columns) continue;
                }
                auto tileObjID = HASH_ID(tileName.c_str());
                auto tileObject = scene->AddObject(tileObjID);
                if (tileObject == entt::null) continue;
                objects[layer.first] = tileObjID; // Legacy last-object lookup.
                objectIDsByLayer[layer.first].push_back(tileObject);
                data.zLayer = layer.first;
                data.tint = WHITE;

                data.position = {tileData.rect.x, tileData.rect.y};
                if (tileData.id != 0)
                {
                    unsigned int localID =
                        tileData.id - tilesetInfo->second.firstGID;
                    int column = localID % tileset->asset.columns;
                    int row = localID / tileset->asset.columns;

                    data.textureID = tileset->asset.textureID;
                    data.sourceRect = {(float)(column * tileSize.x),
                                       (float)(row * tileSize.y),
                                       (float)tileSize.x, (float)tileSize.y};

                    data.destRect = data.sourceRect;
                    data.destRect.x = 0.f;
                    data.destRect.y = 0.f;
                    data.destRect.width = (float)tileData.rect.width;
                    data.destRect.height = (float)tileData.rect.height;
                    data.zLayer = layer.first;

                    const bool h = tileData.flipX;
                    const bool v = tileData.flipY;
                    const bool d = tileData.flipD;

                    bool flipX = false;
                    bool flipY = false;
                    float rotation = 0.0f;

                    if (!d)
                    {
                        flipX = h;
                        flipY = v;
                    }
                    else if (h && v)
                    {
                        rotation = 90.0f;
                        flipX = true;
                    }
                    else if (h)
                    {
                        rotation = 90.0f;
                    }
                    else if (v)
                    {
                        rotation = -90.0f;
                    }
                    else
                    {
                        rotation = 90.0f;
                        flipY = true;
                    }

                    if (flipX)
                        data.sourceRect.width = -data.sourceRect.width;

                    if (flipY)
                        data.sourceRect.height = -data.sourceRect.height;

                    data.rotation = rotation;

                    data.tint = {255, 255, 255,
                                 (unsigned char)(255 * std::clamp(tileData.opacity, 0.f, 1.f))};
                    data.ySort = data.position.y + tileSize.y;

                    if (tileData.isObject)
                    {
                        data.position.x +=
                            (tileData.rect.width / 2.f) - (tileSize.x / 2.f);
                        data.position.y +=
                            (tileData.rect.height / 2.f) - (tileSize.y / 2.f);
                    }
                }
                // Non-tile object markers use their authored top-left position.

                data.properties = tileData.properties;
                data.isTileObject = tileData.isObject;
                data.object = tileObject;

                mapObjects.push_back(data);
            }
        }

        return mapObjects;
    }

    void
    Map::Unload()
    {
        layers.clear();
        tilesets.clear();
        objects.clear();
        objectIDsByLayer.clear();
        size = {};
        tileSize = {};
    }

    void
    Tileset::LoadFromTSJ(const std::string& filePath)
    {
        json tilesetJson = EUTIL::ReadFileToJsonObject(filePath, false);

        Tileset next;
        next.textureID = HASH_ID(tilesetJson.value("image", "").c_str());
        next.columns = tilesetJson.value("columns", 0u);
        next.count = tilesetJson.value("tilecount", 0u);
        if (!next.columns || !next.count) throw std::runtime_error("Invalid or unsupported Tiled tileset dimensions");

        if (tilesetJson.contains("tiles"))
        {
            for (const auto& tileJson : tilesetJson.at("tiles"))
            {
                unsigned int tileID = tileJson.value("id", 0u);
                std::string type = tileJson.value("type", "");
                next.types[tileID] = type;
            }
        }
        *this = std::move(next);
    }

    void
    Tileset::Unload()
    {
        types.clear();
    }

} // namespace lapCore
