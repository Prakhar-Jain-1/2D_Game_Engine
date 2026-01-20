#include "Engine.hpp"

Engine::Engine()
    : window(sf::VideoMode(256, 256), "Tile Engine") {
    window.setFramerateLimit(60);
    tileset.loadFromFile("assets/1 Tiles/FieldsTileset.png");
    MapData map = loadMap("assets/maps/level1.map");

    tileMap.load(
        tileset,
        {32, 32},
        map.tiles,
        map.width,
        map.height
    );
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
    window.draw(tileMap);
    window.display();
}
