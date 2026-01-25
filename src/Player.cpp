#include "Player.hpp"
#include <cmath>
#include <iostream>
using namespace std;

Player::Player() {
    // TEMP visual until animation exists
    static sf::Texture texture;
    texture.loadFromFile("images/red.png");

    sprite.setTexture(texture);
    sf::Vector2u texSize = texture.getSize();
    float scaleX = tileSize / static_cast<float>(texSize.x);
    float scaleY = tileSize / static_cast<float>(texSize.y);
    sprite.setScale(scaleX, scaleY);

    tilePos = {2, 2}; // tile (2,2)
    sprite.setPosition(tilePos.x * tileSize,
                       tilePos.y * tileSize);
    targetPos = sprite.getPosition();
}

void Player::update(float dt, TileMap& tileMap) {

    if (!isMoving) {
        sf::Vector2i dir(0, 0); 

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
            dir.y = -1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
            dir.y = 1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
            dir.x = -1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
            dir.x = 1;

        if (dir != sf::Vector2i(0, 0)) {
            isMoving = tileMap.canTraverse(
                tilePos, tilePos + dir
            );
            if (isMoving){
                tilePos += dir;

                targetPos = {
                    tilePos.x * tileSize,
                    tilePos.y * tileSize
                };
            }
        }
    }

    if (isMoving) {
        sf::Vector2f pos = sprite.getPosition();
        sf::Vector2f delta = targetPos - pos;

        // the dist is of 32px mostly in any one direction and the player is moving 160px/sec which results in 0.2s per tile
        float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y); 

        if (distance <= 1.f) {
            sprite.setPosition(targetPos);
            isMoving = false;
        } else {
            sf::Vector2f direction = delta / distance;
            sprite.move(direction * moveSpeed * dt);
        }
    }
}


void Player::draw(sf::RenderWindow& window) {
    window.draw(sprite);
}

sf::Vector2f Player::getPosition() const {
    return sprite.getPosition();
}

void Player::setPosition(sf::Vector2f pos) {
    sprite.setPosition(pos);
}
