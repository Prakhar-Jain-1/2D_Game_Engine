#include "Player.hpp"
#include <cmath>
#include <stdexcept>

Player::Player() {
    if (!texture.loadFromFile("images/red.png")) {
        throw std::runtime_error("Could not load player texture: images/red.png");
    }

    if (texture.getSize().x == 0 || texture.getSize().y == 0) {
        throw std::runtime_error("Player texture has invalid dimensions: images/red.png");
    }

    sprite.setTexture(texture);
    sf::Vector2u texSize = texture.getSize();
    float scaleX = tileSize / static_cast<float>(texSize.x);
    float scaleY = tileSize / static_cast<float>(texSize.y);
    sprite.setScale(scaleX, scaleY);

    tilePos = {2, 2}; // tile (2,2)
    sprite.setPosition(tileToWorld(tilePos));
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
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
            dir.y = -1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
            dir.y = 1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
            dir.x = -1;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
            dir.x = 1;

        if (dir != sf::Vector2i(0, 0)) {
            isMoving = tileMap.canTraverse(
                tilePos, tilePos + dir
            );
            if (isMoving) {
                tilePos += dir;
                targetPos = tileToWorld(tilePos);
            }
        }
    }

    if (isMoving) {
        sf::Vector2f pos = sprite.getPosition();
        sf::Vector2f delta = targetPos - pos;

        float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y); 
        float step = moveSpeed * dt;

        if (distance <= step) {
            sprite.setPosition(targetPos);
            isMoving = false;
        } else {
            sf::Vector2f direction = delta / distance;
            sprite.move(direction * step);
        }
    }
}


void Player::draw(sf::RenderWindow& window) {
    window.draw(sprite);
}

sf::Vector2f Player::getPosition() const {
    return sprite.getPosition();
}

sf::Vector2f Player::getCenter() const {
    return sprite.getPosition() + sf::Vector2f(tileSize * 0.5f, tileSize * 0.5f);
}

void Player::setPosition(sf::Vector2f pos) {
    sprite.setPosition(pos);
    targetPos = pos;
    tilePos = {
        static_cast<int>(std::round(pos.x / tileSize)),
        static_cast<int>(std::round(pos.y / tileSize))
    };
    isMoving = false;
}

sf::Vector2f Player::tileToWorld(sf::Vector2i tile) const {
    return {
        static_cast<float>(tile.x * tileSize),
        static_cast<float>(tile.y * tileSize)
    };
}
