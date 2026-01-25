#include "TileMap.hpp"

bool TileMap::load(const sf::Texture& tileset,
                   sf::Vector2u tileSize,
                   const std::vector<sf::Vector2i>& tiles,
                   unsigned w,
                   unsigned h) {
    texture = &tileset;
    width = w;
    height = h;
    vertices.setPrimitiveType(sf::Quads);
    vertices.resize(width * height * 4);
    tileTypes.resize(width * height);
    for (unsigned i = 0; i < width; ++i) {
        for (unsigned j = 0; j < height; ++j) {
            int tileNumber = tiles[i + j * width].x;
            tileTypes[i + j * width] = static_cast<TileType>(tiles[i + j * width].y);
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


bool TileMap::canTraverse(sf::Vector2i currTile, sf::Vector2i targetTile) const {
    if(targetTile.x < 0 || targetTile.x >= static_cast<int>(width) ||
       targetTile.y < 0 || targetTile.y >= static_cast<int>(height)) {
        return false;
    }
    int CurrTileNumber = currTile.x + currTile.y * width;
    int TargetTileNumber = targetTile.x + targetTile.y * width;
    if (tileTypes[TargetTileNumber] == WALL){
        return false;
    }
    if(tileTypes[TargetTileNumber] == EMPTY){
        return false;
    }
    if (tileTypes[TargetTileNumber] == WATER){
        return tileTypes[CurrTileNumber] == WATER;
    }
    if (tileTypes[CurrTileNumber] == WATER){
        return false;
    }
    return true;
    
} 


void TileMap::draw(sf::RenderTarget& target,
                   sf::RenderStates states) const {
    states.transform *= getTransform();
    states.texture = texture;
    target.draw(vertices, states);
}
