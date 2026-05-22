#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

struct MapData {
    unsigned width = 0;
    unsigned height = 0;
    sf::Vector2u tileSize = {32, 32};
    std::string tilesetPath = "assets/1 Tiles/FieldsTilesetFull.png";
    std::vector<sf::Vector2i> tiles;
};

MapData loadMap(const std::string& path);
