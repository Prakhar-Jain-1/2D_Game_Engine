#pragma once
#include "TileMap.hpp"
#include "MapLoader.hpp"
#include "Player.hpp"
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
    sf::Texture tileset;
    TileMap tileMap;

    Player player;
    sf::View camera;
};
