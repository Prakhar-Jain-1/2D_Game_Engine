#include "Engine.hpp"

Engine::Engine()
    : window(sf::VideoMode(800, 600), "Tile Engine") {
    window.setFramerateLimit(60);
}

void Engine::run() {
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        processEvents();
        update(dt);
        render();
    }
}

void Engine::processEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed)
            window.close();
    }
}

void Engine::update(float) {
    // Game logic later
}

void Engine::render() {
    window.clear(sf::Color::Black);
    window.display();
}
