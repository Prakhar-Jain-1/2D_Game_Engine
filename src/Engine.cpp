#include "Engine.hpp"
#include <algorithm>
#include <string>
#include <stdexcept>

namespace {
constexpr unsigned WindowWidth = 1024;
constexpr unsigned WindowHeight = 1024;
constexpr float CameraWorldHeight = 512.f;
const char* TilesetPath = "assets/1 Tiles/FieldsTileset.png";
const char* MapPath = "assets/maps/level1.map";

float clampCameraAxis(float target, float viewSize, float worldSize) {
    if (worldSize <= 0.f) {
        return target;
    }

    if (worldSize <= viewSize) {
        return worldSize * 0.5f;
    }

    return std::clamp(target, viewSize * 0.5f, worldSize - viewSize * 0.5f);
}
}

Engine::Engine()
    : window(sf::VideoMode(WindowWidth, WindowHeight), "Tile Engine") {
    window.setFramerateLimit(60);

    if (!tileset.loadFromFile(TilesetPath)) {
        throw std::runtime_error(std::string("Could not load tileset: ") + TilesetPath);
    }

    MapData map = loadMap(MapPath);

    if (!tileMap.load(
        tileset,
        {32, 32},
        map.tiles,
        map.width,
        map.height
    )) {
        throw std::runtime_error(std::string("Could not build tile map from: ") + MapPath);
    }

    camera = window.getDefaultView();
    configureCamera(window.getSize().x, window.getSize().y);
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

        if (event.type == sf::Event::Resized)
            configureCamera(event.size.width, event.size.height);
    }
}

void Engine::update(float dt) {
    player.update(dt, tileMap);
    updateCamera();
}

void Engine::render() {
    window.clear(sf::Color::Black);
    window.draw(tileMap);
    player.draw(window);
    window.display();
}

void Engine::configureCamera(unsigned windowWidth, unsigned windowHeight) {
    if (windowHeight == 0) {
        return;
    }

    float aspectRatio = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);
    camera.setSize(CameraWorldHeight * aspectRatio, CameraWorldHeight);
    updateCamera();
}

void Engine::updateCamera() {
    sf::Vector2f center = player.getCenter();
    sf::Vector2f viewSize = camera.getSize();
    sf::Vector2f mapSize = tileMap.getPixelSize();

    center.x = clampCameraAxis(center.x, viewSize.x, mapSize.x);
    center.y = clampCameraAxis(center.y, viewSize.y, mapSize.y);

    camera.setCenter(center);
    window.setView(camera);
}
