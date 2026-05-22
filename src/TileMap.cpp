#include "TileMap.hpp"

bool TileMap::load(const sf::Texture& tileset,
                   sf::Vector2u newTileSize,
                   const std::vector<sf::Vector2i>& tiles,
                   unsigned w,
                   unsigned h) {
    if (w == 0 || h == 0 || newTileSize.x == 0 || newTileSize.y == 0) {
        return false;
    }

    if (tiles.size() != static_cast<std::size_t>(w) * h) {
        return false;
    }

    const unsigned tilesPerRow = tileset.getSize().x / newTileSize.x;
    const unsigned tilesPerColumn = tileset.getSize().y / newTileSize.y;
    if (tilesPerRow == 0 || tilesPerColumn == 0) {
        return false;
    }

    texture = &tileset;
    width = w;
    height = h;
    tileSize = newTileSize;

    vertices.setPrimitiveType(sf::Quads);
    vertices.resize(width * height * 4);
    tileTypes.assign(width * height, EMPTY);

    for (unsigned i = 0; i < width; ++i) {
        for (unsigned j = 0; j < height; ++j) {
            const std::size_t index = i + j * width;
            const int tileNumber = tiles[index].x;
            const int tileType = tiles[index].y;

            if (tileType < EMPTY || tileType > WALL) {
                return false;
            }

            tileTypes[index] = static_cast<TileType>(tileType);

            sf::Vertex* quad = &vertices[index * 4];

            if (tileNumber < 0) {
                quad[0].color = sf::Color::Transparent;
                quad[1].color = sf::Color::Transparent;
                quad[2].color = sf::Color::Transparent;
                quad[3].color = sf::Color::Transparent;
                continue;
            }

            if (static_cast<unsigned>(tileNumber) >= tilesPerRow * tilesPerColumn) {
                return false;
            }

            quad[0].color = sf::Color::White;
            quad[1].color = sf::Color::White;
            quad[2].color = sf::Color::White;
            quad[3].color = sf::Color::White;

            const unsigned tu = static_cast<unsigned>(tileNumber) % tilesPerRow;
            const unsigned tv = static_cast<unsigned>(tileNumber) / tilesPerRow;

            quad[0].position = {i * tileSize.x * 1.f, j * tileSize.y * 1.f};
            quad[1].position = {(i + 1) * tileSize.x * 1.f, j * tileSize.y * 1.f};
            quad[2].position = {(i + 1) * tileSize.x * 1.f, (j + 1) * tileSize.y * 1.f};
            quad[3].position = {i * tileSize.x * 1.f, (j + 1) * tileSize.y * 1.f};

            quad[0].texCoords = {tu * tileSize.x * 1.f, tv * tileSize.y * 1.f};
            quad[1].texCoords = {(tu + 1) * tileSize.x * 1.f, tv * tileSize.y * 1.f};
            quad[2].texCoords = {(tu + 1) * tileSize.x * 1.f, (tv + 1) * tileSize.y * 1.f};
            quad[3].texCoords = {tu * tileSize.x * 1.f, (tv + 1) * tileSize.y * 1.f};
        }
    }
    return true;
}


bool TileMap::canTraverse(sf::Vector2i currTile, sf::Vector2i targetTile) const {
    if (!containsTile(currTile) || !containsTile(targetTile)) {
        return false;
    }

    const std::size_t currTileNumber = currTile.x + currTile.y * width;
    const std::size_t targetTileNumber = targetTile.x + targetTile.y * width;

    if (tileTypes[targetTileNumber] == WALL) {
        return false;
    }

    if (tileTypes[targetTileNumber] == EMPTY) {
        return false;
    }

    if (tileTypes[targetTileNumber] == WATER) {
        return tileTypes[currTileNumber] == WATER;
    }

    if (tileTypes[currTileNumber] == WATER) {
        return false;
    }

    return true;
}

sf::Vector2u TileMap::getMapSize() const {
    return {width, height};
}

sf::Vector2u TileMap::getTileSize() const {
    return tileSize;
}

sf::Vector2f TileMap::getPixelSize() const {
    return {
        static_cast<float>(width * tileSize.x),
        static_cast<float>(height * tileSize.y)
    };
}

bool TileMap::containsTile(sf::Vector2i tile) const {
    return tile.x >= 0 &&
           tile.y >= 0 &&
           tile.x < static_cast<int>(width) &&
           tile.y < static_cast<int>(height);
}


void TileMap::draw(sf::RenderTarget& target,
                   sf::RenderStates states) const {
    states.transform *= getTransform();
    states.texture = texture;
    target.draw(vertices, states);
}
