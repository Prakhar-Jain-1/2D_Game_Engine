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

private:
    sf::VertexArray vertices;
    unsigned width;
    unsigned height;
    const sf::Texture* texture;
    std::vector<TileType> tileTypes;
    virtual void draw(sf::RenderTarget& target,
                      sf::RenderStates states) const;

};

