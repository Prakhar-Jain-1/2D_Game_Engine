#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
enum TileType {
    EMPTY = 0,
    GRASS = 1,
    DIRT = 2,
    WATER = 3,
    WALL = 4
};

class TileMap : public sf::Drawable, public sf::Transformable {
public:
    bool load(const sf::Texture& tileset,
              sf::Vector2u tileSize,
              const std::vector<sf::Vector2i>& tiles,
              unsigned width,
              unsigned height);
    bool canTraverse(sf::Vector2i currTile, sf::Vector2i targetTile) const;
    sf::Vector2u getMapSize() const;
    sf::Vector2u getTileSize() const;
    sf::Vector2f getPixelSize() const;

private:
    bool containsTile(sf::Vector2i tile) const;

    sf::VertexArray vertices;
    unsigned width = 0;
    unsigned height = 0;
    sf::Vector2u tileSize = {0, 0};
    const sf::Texture* texture = nullptr;
    std::vector<TileType> tileTypes;
    void draw(sf::RenderTarget& target,
              sf::RenderStates states) const override;

};
