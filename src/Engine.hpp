#pragma once
#include <SFML/Graphics.hpp>

class Engine {
public:
    Engine();
    void run();

private:
    void processEvents();
    void update(float dt);
    void render();

    sf::RenderWindow window;
    sf::Clock clock;
};
