#pragma once
#include <SFML/Graphics.hpp>
#include "TileMap.hpp"
class Player {
public:
    Player();

    void update(float dt, TileMap& tileMap);
    void draw(sf::RenderWindow& window);

    sf::Vector2f getPosition() const;
    sf::Vector2f getCenter() const;
    void setPosition(sf::Vector2f pos);

private:
    sf::Vector2f tileToWorld(sf::Vector2i tile) const;

    sf::Texture texture;
    sf::Sprite sprite;

    sf::Vector2i tilePos;
    sf::Vector2f targetPos;
    const int tileSize = 32;
    float moveSpeed = 160.f; // pixels/sec
    bool isMoving = false;
};
