#include "TileMap.hpp"

bool TileMap::load(const sf::Texture& tileset,
                   sf::Vector2u tileSize,
                   const std::vector<int>& tiles,
                   unsigned width,
                   unsigned height) {
    texture = &tileset;
    vertices.setPrimitiveType(sf::Quads);
    vertices.resize(width * height * 4);

    for (unsigned i = 0; i < width; ++i) {
        for (unsigned j = 0; j < height; ++j) {
            int tileNumber = tiles[i + j * width];

            int tu = tileNumber % (tileset.getSize().x / tileSize.x);
            int tv = tileNumber / (tileset.getSize().x / tileSize.x);

            sf::Vertex* quad = &vertices[(i + j * width) * 4];

            quad[0].position = {i * tileSize.x, j * tileSize.y};
            quad[1].position = {(i + 1) * tileSize.x, j * tileSize.y};
            quad[2].position = {(i + 1) * tileSize.x, (j + 1) * tileSize.y};
            quad[3].position = {i * tileSize.x, (j + 1) * tileSize.y};

            quad[0].texCoords = {tu * tileSize.x, tv * tileSize.y};
            quad[1].texCoords = {(tu + 1) * tileSize.x, tv * tileSize.y};
            quad[2].texCoords = {(tu + 1) * tileSize.x, (tv + 1) * tileSize.y};
            quad[3].texCoords = {tu * tileSize.x, (tv + 1) * tileSize.y};
        }
    }
    return true;
}

void TileMap::draw(sf::RenderTarget& target,
                   sf::RenderStates states) const {
    states.transform *= getTransform();
    states.texture = texture;
    target.draw(vertices, states);
}
