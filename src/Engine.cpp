#include "Engine.hpp"

Engine::Engine()
    : window(sf::VideoMode(1024, 1024), "Tile Engine") {
    window.setFramerateLimit(60);
    camera = window.getDefaultView();
    tileset.loadFromFile("assets/1 Tiles/FieldsTileset.png");
    MapData map = loadMap("assets/maps/leveltest.map");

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

void Engine::update(float dt) {
    player.update(dt, tileMap);

    camera.setCenter(player.getPosition());
    window.setView(camera);
}

void Engine::render() {
    window.clear(sf::Color::Black);
    window.draw(tileMap);
    player.draw(window);
    window.display();
}
