#include "Player.hpp"

Player::Player() {
    shape.setSize({32.f, 32.f});
    shape.setFillColor(sf::Color::Red);
    shape.setPosition(100.f, 100.f);
}

void Player::update(float dt) {
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        shape.move(0, -speed * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        shape.move(0, speed * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        shape.move(-speed * dt, 0);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        shape.move(speed * dt, 0);
}

void Player::draw(sf::RenderWindow& window) {
    window.draw(shape);
}
