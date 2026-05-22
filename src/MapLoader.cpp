#include "MapLoader.hpp"
#include "TileMap.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
std::string trim(const std::string& value) {
    const std::string whitespace = " \t\r\n";
    const std::size_t begin = value.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }

    const std::size_t end = value.find_last_not_of(whitespace);
    return value.substr(begin, end - begin + 1);
}

bool readDimensions(const std::string& line, unsigned& width, unsigned& height) {
    std::istringstream input(line);
    return static_cast<bool>(input >> width >> height);
}

sf::Vector2i parseTileToken(const std::string& token, std::size_t tileIndex, const std::string& path) {
    const std::size_t separator = token.find(',');
    if (separator == std::string::npos) {
        std::ostringstream message;
        message << "Invalid map tile entry " << tileIndex << " in: " << path;
        throw std::runtime_error(message.str());
    }

    int tileId = 0;
    int tileType = 0;

    try {
        tileId = std::stoi(token.substr(0, separator));
        tileType = std::stoi(token.substr(separator + 1));
    } catch (const std::exception&) {
        std::ostringstream message;
        message << "Invalid map tile entry " << tileIndex << " in: " << path;
        throw std::runtime_error(message.str());
    }

    if (tileType < EMPTY || tileType > WALL) {
        std::ostringstream message;
        message << "Invalid tile type " << tileType << " at entry " << tileIndex << " in: " << path;
        throw std::runtime_error(message.str());
    }

    return {tileId, tileType};
}
}

MapData loadMap(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Could not open map file: " + path);
    }

    MapData map;
    std::vector<std::string> tileLines;
    bool foundDimensions = false;
    std::string line;

    while (std::getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (!foundDimensions && line.rfind("tileset ", 0) == 0) {
            map.tilesetPath = trim(line.substr(8));
            if (map.tilesetPath.empty()) {
                throw std::runtime_error("Map tileset path is empty in: " + path);
            }
            continue;
        }

        if (!foundDimensions && line.rfind("tile_size ", 0) == 0) {
            std::istringstream input(line.substr(10));
            if (!(input >> map.tileSize.x >> map.tileSize.y) ||
                map.tileSize.x == 0 ||
                map.tileSize.y == 0) {
                throw std::runtime_error("Invalid tile_size in: " + path);
            }
            continue;
        }

        if (!foundDimensions) {
            if (!readDimensions(line, map.width, map.height)) {
                throw std::runtime_error("Could not read map dimensions from: " + path);
            }
            foundDimensions = true;
        } else {
            tileLines.push_back(line);
        }
    }

    if (map.width == 0 || map.height == 0) {
        throw std::runtime_error("Map dimensions must be greater than zero: " + path);
    }

    if (map.width > map.tiles.max_size() / map.height) {
        throw std::runtime_error("Map dimensions are too large: " + path);
    }

    map.tiles.resize(map.width * map.height);
    std::size_t tileIndex = 0;

    for (const std::string& tileLine : tileLines) {
        std::istringstream input(tileLine);
        std::string token;

        while (input >> token) {
            if (tileIndex >= map.tiles.size()) {
                throw std::runtime_error("Map has more tile entries than expected: " + path);
            }

            map.tiles[tileIndex] = parseTileToken(token, tileIndex, path);
            ++tileIndex;
        }
    }

    if (tileIndex != map.tiles.size()) {
        std::ostringstream message;
        message << "Map expected " << map.tiles.size() << " tile entries but found " << tileIndex << " in: " << path;
        throw std::runtime_error(message.str());
    }

    return map;
}
