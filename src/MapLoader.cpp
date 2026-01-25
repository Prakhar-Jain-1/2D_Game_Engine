#include "MapLoader.hpp"
#include <fstream>

MapData loadMap(const std::string& path) {
    std::ifstream file(path);
    MapData map;

    file >> map.width >> map.height;
    map.tiles.resize(map.width * map.height);

    for (unsigned i = 0; i < map.tiles.size(); ++i){
        file >> map.tiles[i].x;
        file.ignore(1);
        file >> map.tiles[i].y;
    }

    return map;
}
