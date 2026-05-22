#include "MapLoader.hpp"
#include "TileMap.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

MapData loadMap(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Could not open map file: " + path);
    }

    MapData map;

    if (!(file >> map.width >> map.height)) {
        throw std::runtime_error("Could not read map dimensions from: " + path);
    }

    if (map.width == 0 || map.height == 0) {
        throw std::runtime_error("Map dimensions must be greater than zero: " + path);
    }

    if (map.width > map.tiles.max_size() / map.height) {
        throw std::runtime_error("Map dimensions are too large: " + path);
    }

    map.tiles.resize(map.width * map.height);

    for (std::size_t i = 0; i < map.tiles.size(); ++i) {
        int tileId = 0;
        int tileType = 0;
        char separator = '\0';

        if (!(file >> tileId >> separator >> tileType) || separator != ',') {
            std::ostringstream message;
            message << "Invalid map tile entry " << i << " in: " << path;
            throw std::runtime_error(message.str());
        }

        if (tileType < EMPTY || tileType > WALL) {
            std::ostringstream message;
            message << "Invalid tile type " << tileType << " at entry " << i << " in: " << path;
            throw std::runtime_error(message.str());
        }

        map.tiles[i] = {tileId, tileType};
    }

    return map;
}
