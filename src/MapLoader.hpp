#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

struct MapData {
    unsigned width = 0;
    unsigned height = 0;
    std::vector<sf::Vector2i> tiles;
};

MapData loadMap(const std::string& path);
