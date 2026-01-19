#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

class TileMap : public sf::Drawable, public sf::Transformable {
public:
    bool load(const sf::Texture& tileset,
              sf::Vector2u tileSize,
              const std::vector<int>& tiles,
              unsigned width,
              unsigned height);

private:
    sf::VertexArray vertices;
    const sf::Texture* texture;

    virtual void draw(sf::RenderTarget& target,
                      sf::RenderStates states) const;
};

