#pragma once
#include <SFML/Graphics.hpp>
#include "TileMap.hpp"
class Player {
public:
    Player();

    void update(float dt, TileMap& tileMap);
    void draw(sf::RenderWindow& window);

    sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f pos);

private:
    sf::Sprite sprite;

    sf::Vector2i tilePos;
    sf::Vector2f targetPos;
    const int tileSize = 32;
    float moveSpeed = 160.f; // pixels/sec
    bool isMoving = false;
};
