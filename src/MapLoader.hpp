#pragma once
#include <vector>
#include <string>

struct MapData {
    unsigned width, height;
    std::vector<int> tiles;
};

MapData loadMap(const std::string& path);

