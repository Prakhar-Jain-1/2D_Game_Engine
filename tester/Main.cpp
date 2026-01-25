#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <algorithm>

// ==========================
// Constants & Enums
// ==========================
const int TILE_SIZE = 32;

enum TileType {
    EMPTY = 0,
    GRASS = 1,
    DIRT = 2,
    WATER = 3,
    WALL = 4
};

enum EditorState {
    STATE_EDITING,
    STATE_RESIZE_WIDTH,
    STATE_RESIZE_HEIGHT
};

// ==========================
// Data Structures
// ==========================
struct EditorTile {
    int id = -1;       
    int type = 0;      
};

struct TileAsset {
    int id;
    sf::Texture texture;
};

// ==========================
// Button Class for UI
// ==========================
class Button {
public:
    Button(const std::string& label, const sf::Font& font, sf::Vector2f pos, sf::Vector2f size, sf::Color color) {
        shape.setPosition(pos);
        shape.setSize(size);
        shape.setFillColor(color);
        shape.setOutlineThickness(1);
        shape.setOutlineColor(sf::Color::White);

        text.setFont(font);
        text.setString(label);
        text.setCharacterSize(14);
        text.setFillColor(sf::Color::White);
        
        // Center text
        sf::FloatRect textRect = text.getLocalBounds();
        text.setOrigin(textRect.left + textRect.width/2.0f, textRect.top + textRect.height/2.0f);
        text.setPosition(pos.x + size.x/2.0f, pos.y + size.y/2.0f);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
        window.draw(text);
    }

    bool isClicked(sf::Vector2i mousePos) {
        return shape.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y);
    }

    void setColor(sf::Color c) { shape.setFillColor(c); }

private:
    sf::RectangleShape shape;
    sf::Text text;
};

// ==========================
// Tile Palette UI
// ==========================
class TilePalette {
public:
    bool loadFromSheet(const std::string& sheetPath, unsigned tileSize) {
        tiles.clear();
        sf::Image sheetImage;
        if (!sheetImage.loadFromFile(sheetPath)) {
            std::cout << "[ERROR] Failed to load spritesheet: " << sheetPath << "\n";
            return false;
        }

        unsigned sheetW = sheetImage.getSize().x;
        unsigned sheetH = sheetImage.getSize().y;
        unsigned cols = sheetW / tileSize;
        unsigned rows = sheetH / tileSize;

        int count = 0;
        for (unsigned y = 0; y < rows; ++y) {
            for (unsigned x = 0; x < cols; ++x) {
                TileAsset t;
                t.id = count++;
                t.texture.loadFromImage(sheetImage, sf::IntRect(x * tileSize, y * tileSize, tileSize, tileSize));
                tiles.push_back(std::move(t));
            }
        }
        if (tiles.empty()) return false;
        selectedIndex = 0;
        return true;
    }

    void draw(sf::RenderWindow& window) {
        sf::RectangleShape panel;
        panel.setPosition(pos.x - 10.f, 0.f);
        panel.setSize({(float)(cols * (size + pad) + 20.f), (float)window.getSize().y});
        panel.setFillColor(sf::Color(30, 30, 30));
        window.draw(panel);

        for (int i = 0; i < (int)tiles.size(); i++) {
            sf::Vector2f tilePos = getTileDrawPos(i);
            tilePos.y -= scroll;

            if (tilePos.y + size < 0 || tilePos.y > window.getSize().y) continue;

            sf::Sprite s;
            s.setTexture(tiles[i].texture);
            float scale = std::min(size / tiles[i].texture.getSize().x, size / tiles[i].texture.getSize().y);
            s.setScale(scale, scale);
            s.setPosition(tilePos);

            window.draw(s);

            if (i == selectedIndex) {
                sf::RectangleShape box;
                box.setPosition(tilePos);
                box.setSize({size, size});
                box.setFillColor(sf::Color::Transparent);
                box.setOutlineThickness(2.f);
                box.setOutlineColor(sf::Color::Yellow);
                window.draw(box);
            }
        }
    }

    bool handleClick(const sf::RenderWindow& window) {
        auto m = sf::Mouse::getPosition(window);
        sf::Vector2f mouse((float)m.x, (float)m.y);
        for (int i = 0; i < (int)tiles.size(); i++) {
            sf::FloatRect r = getTileBounds(i);
            r.top -= scroll;
            if (r.contains(mouse)) {
                selectedIndex = i;
                return true;
            }
        }
        return false;
    }

    void scrollBy(float dy) {
        scroll += dy;
        if (scroll < 0.f) scroll = 0.f;
    }

    void setLayout(sf::Vector2f startPos, int columns, float cellSize) {
        pos = startPos; cols = columns; size = cellSize;
    }
    
    int getSelectedIndex() const { return selectedIndex; }
    
    const TileAsset* getTile(int index) const {
        if (index < 0 || index >= (int)tiles.size()) return nullptr;
        return &tiles[index];
    }

    // Helper to get bottom of palette for placing other UI elements
    float getBottomY() const {
        return 400.f; // Approximate fixed position for simplicity
    }

private:
    std::vector<TileAsset> tiles;
    sf::Vector2f pos = {700.f, 20.f};
    int cols = 4; float size = 48.f; float pad = 8.f;
    int selectedIndex = -1; float scroll = 0.f;

    sf::Vector2f getTileDrawPos(int index) const {
        return {pos.x + (index % cols) * (size + pad), pos.y + (index / cols) * (size + pad)};
    }
    sf::FloatRect getTileBounds(int index) const {
        sf::Vector2f p = getTileDrawPos(index);
        return sf::FloatRect(p.x, p.y, size, size);
    }
};

// ==========================
// Map Data
// ==========================
struct MapData {
    unsigned width = 0, height = 0;
    std::vector<EditorTile> tiles; 

    void init(unsigned w, unsigned h) {
        width = w; height = h;
        tiles.resize(width * height);
    }

    EditorTile& at(unsigned x, unsigned y) { return tiles[y * width + x]; }

    void resizeMap(unsigned newW, unsigned newH) {
        if (newW == 0 || newH == 0) return;
        std::vector<EditorTile> newTiles(newW * newH);
        unsigned copyW = std::min(width, newW);
        unsigned copyH = std::min(height, newH);

        for (unsigned y = 0; y < copyH; ++y) {
            for (unsigned x = 0; x < copyW; ++x) {
                newTiles[y * newW + x] = tiles[y * width + x];
            }
        }
        width = newW; height = newH;
        tiles = std::move(newTiles);
    }
};

// ==========================
// Map Editor Class
// ==========================
class MapEditor {
public:
    MapEditor(unsigned mapW, unsigned mapH, unsigned tileSize, float paletteStartX)
        : tileSize(tileSize), paletteStartX(paletteStartX)
    {
        map.init(mapW, mapH);
        if (!font.loadFromFile("arial.ttf")) {
            // Fallback: try standard windows font if local fails
            if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
                // 3. Try another common Ubuntu font (Liberation Sans)
                if (!font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf")) {
                    std::cout << "[ERROR] Could not load any font. Text will not display.\n";
                    std::cout << "Please place a .ttf file named 'arial.ttf' in the folder.\n";
                }
            }
        }
        
        // Initialize Type Buttons
        float btnW = 80.f;
        float btnH = 30.f;
        float startX = paletteStartX + 10.f;
        float startY = 500.f; // Below palette area

        typeButtons.push_back(Button("Grass (1)", font, {startX, startY}, {btnW, btnH}, sf::Color(0, 100, 0)));
        typeButtons.push_back(Button("Dirt (2)", font, {startX + 90, startY}, {btnW, btnH}, sf::Color(100, 50, 0)));
        typeButtons.push_back(Button("Water (3)", font, {startX, startY + 40}, {btnW, btnH}, sf::Color(0, 0, 150)));
        typeButtons.push_back(Button("Wall (4)", font, {startX + 90, startY + 40}, {btnW, btnH}, sf::Color(100, 0, 0)));
    }

    void setPalette(TilePalette* p) { palette = p; }

    void handleEvent(sf::RenderWindow& window, sf::Event& e) {
        // --- Resize Mode ---
        if (state != STATE_EDITING) {
            if (e.type == sf::Event::TextEntered) {
                if (e.text.unicode >= '0' && e.text.unicode <= '9') {
                    resizeBuffer += static_cast<char>(e.text.unicode);
                }
                else if (e.text.unicode == 8 && !resizeBuffer.empty()) { // Backspace
                    resizeBuffer.pop_back();
                }
            }
            if (e.type == sf::Event::KeyPressed) {
                if (e.key.code == sf::Keyboard::Enter) {
                    int val = resizeBuffer.empty() ? 0 : std::stoi(resizeBuffer);
                    if (state == STATE_RESIZE_WIDTH) {
                        newWidth = val;
                        state = STATE_RESIZE_HEIGHT;
                        resizeBuffer = "";
                    } else if (state == STATE_RESIZE_HEIGHT) {
                        newHeight = val;
                        if (newWidth > 0 && newHeight > 0) map.resizeMap(newWidth, newHeight);
                        state = STATE_EDITING;
                    }
                }
                if (e.key.code == sf::Keyboard::Escape) {
                    state = STATE_EDITING;
                }
            }
            return; // Block other inputs while resizing
        }

        // --- Editing Mode ---
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::S) saveToFile("../assets/maps/level1.map"); 
            if (e.key.code == sf::Keyboard::L) loadFromFile("../assets/maps/level1.map");
            if (e.key.code == sf::Keyboard::C) map.init(map.width, map.height);
            
            if (e.key.code == sf::Keyboard::Num1) currentType = GRASS;
            if (e.key.code == sf::Keyboard::Num2) currentType = DIRT;
            if (e.key.code == sf::Keyboard::Num3) currentType = WATER;
            if (e.key.code == sf::Keyboard::Num4) currentType = WALL;
            
            if (e.key.code == sf::Keyboard::R) {
                state = STATE_RESIZE_WIDTH;
                resizeBuffer = "";
                newWidth = 0; newHeight = 0;
            }

            if (e.key.code == sf::Keyboard::V) showOverlay = !showOverlay;
        }

        // Mouse Interactions
        if (e.type == sf::Event::MouseWheelScrolled && palette) {
            if (sf::Mouse::getPosition(window).x >= (int)paletteStartX)
                palette->scrollBy(-e.mouseWheelScroll.delta * 30.f);
        }

        if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2i mousePos = sf::Mouse::getPosition(window);
            
            // Handle Type Buttons
            if (mousePos.x >= (int)paletteStartX) {
                if (typeButtons[0].isClicked(mousePos)) currentType = GRASS;
                else if (typeButtons[1].isClicked(mousePos)) currentType = DIRT;
                else if (typeButtons[2].isClicked(mousePos)) currentType = WATER;
                else if (typeButtons[3].isClicked(mousePos)) currentType = WALL;
                else if (palette) palette->handleClick(window);
            } 
            else if (e.mouseButton.button == sf::Mouse::Left) {
                paintAtMouse(window);
            }
            else if (e.mouseButton.button == sf::Mouse::Right) {
                eraseAtMouse(window);
            }
        }

        if (e.type == sf::Event::MouseMoved) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
                if (sf::Mouse::getPosition(window).x < (int)paletteStartX) paintAtMouse(window);
            }
            if (sf::Mouse::isButtonPressed(sf::Mouse::Right)) eraseAtMouse(window);
        }
    }

    void draw(sf::RenderWindow& window) {
        drawMap(window);
        if (showOverlay) drawTypeOverlay(window);
        drawGrid(window);
        drawDivider(window);
        drawHover(window);
        drawUI(window);
        
        if (state != STATE_EDITING) drawResizeDialog(window);
    }

private:
    MapData map;
    unsigned tileSize;
    TilePalette* palette = nullptr;
    float paletteStartX;
    sf::Font font;
    
    int currentType = GRASS;
    bool showOverlay = false;
    
    // Resize State
    EditorState state = STATE_EDITING;
    std::string resizeBuffer;
    int newWidth = 0, newHeight = 0;

    std::vector<Button> typeButtons;

    // --- Drawing ---
    void drawMap(sf::RenderWindow& window) {
        if (!palette) return;
        for (unsigned y = 0; y < map.height; y++) {
            for (unsigned x = 0; x < map.width; x++) {
                EditorTile& t = map.at(x, y);
                if (t.id < 0) continue;
                const TileAsset* asset = palette->getTile(t.id);
                if (!asset) continue;

                sf::Sprite s;
                s.setTexture(asset->texture);
                s.setPosition((float)(x * tileSize), (float)(y * tileSize));
                window.draw(s);
            }
        }
    }

    void drawTypeOverlay(sf::RenderWindow& window) {
        sf::RectangleShape cell({(float)tileSize, (float)tileSize});
        for (unsigned y = 0; y < map.height; y++) {
            for (unsigned x = 0; x < map.width; x++) {
                EditorTile& t = map.at(x, y);
                if (t.id == -1) continue; 

                sf::Color c = sf::Color::Transparent;
                switch(t.type) {
                    case WALL: c = sf::Color(255, 0, 0, 100); break;  
                    case WATER: c = sf::Color(0, 0, 255, 100); break; 
                    case GRASS: c = sf::Color(0, 255, 0, 50); break;  
                    case DIRT: c = sf::Color(139, 69, 19, 100); break;
                }
                cell.setPosition((float)(x * tileSize), (float)(y * tileSize));
                cell.setFillColor(c);
                window.draw(cell);
            }
        }
    }

    void drawGrid(sf::RenderWindow& window) {
        sf::VertexArray lines(sf::Lines);
        float mapWidthPx = map.width * tileSize * 1.f;
        float mapHeightPx = map.height * tileSize * 1.f;
        for (unsigned x = 0; x <= map.width; x++) {
            lines.append(sf::Vertex({x * tileSize * 1.f, 0.f}, sf::Color(255, 255, 255, 50)));
            lines.append(sf::Vertex({x * tileSize * 1.f, mapHeightPx}, sf::Color(255, 255, 255, 50)));
        }
        for (unsigned y = 0; y <= map.height; y++) {
            lines.append(sf::Vertex({0.f, y * tileSize * 1.f}, sf::Color(255, 255, 255, 50)));
            lines.append(sf::Vertex({mapWidthPx, y * tileSize * 1.f}, sf::Color(255, 255, 255, 50)));
        }
        window.draw(lines);
    }

    void drawDivider(sf::RenderWindow& window) {
        sf::RectangleShape div;
        div.setPosition(paletteStartX - 4.f, 0.f);
        div.setSize({4.f, (float)window.getSize().y});
        div.setFillColor(sf::Color(60, 60, 60));
        window.draw(div);
    }

    void drawUI(sf::RenderWindow& window) {
        // Draw Type Buttons
        for (auto& btn : typeButtons) btn.draw(window);

        // Highlight active type
        sf::RectangleShape highlight;
        highlight.setFillColor(sf::Color::Transparent);
        highlight.setOutlineColor(sf::Color::Yellow);
        highlight.setOutlineThickness(3);
        
        int idx = 0;
        if (currentType == DIRT) idx = 1;
        if (currentType == WATER) idx = 2;
        if (currentType == WALL) idx = 3;
        
        // Simple hack to find pos since we created them in order
        sf::Vector2f pos = typeButtons[idx].isClicked({0,0}) ? sf::Vector2f(0,0) : sf::Vector2f(paletteStartX + 10.f + (idx%2)*90, 500.f + (idx/2)*40);
        highlight.setPosition(pos);
        highlight.setSize({80.f, 30.f});
        window.draw(highlight);

        // Status Bar
        sf::Text status;
        status.setFont(font);
        status.setCharacterSize(16);
        status.setFillColor(sf::Color::White);
        status.setPosition(10.f, window.getSize().y - 25.f);
        
        std::string typeName = "Grass";
        if (currentType == DIRT) typeName = "Dirt";
        if (currentType == WATER) typeName = "Water";
        if (currentType == WALL) typeName = "Wall";

        status.setString("Map: " + std::to_string(map.width) + "x" + std::to_string(map.height) + 
                         " | Selected: " + typeName + " | Press 'R' to Resize, 'V' for Overlay");
        window.draw(status);
    }

    void drawResizeDialog(sf::RenderWindow& window) {
        sf::RectangleShape overlay({(float)window.getSize().x, (float)window.getSize().y});
        overlay.setFillColor(sf::Color(0, 0, 0, 150));
        window.draw(overlay);

        sf::Vector2f center(window.getSize().x / 2.f, window.getSize().y / 2.f);
        sf::RectangleShape box({300.f, 150.f});
        box.setOrigin(150.f, 75.f);
        box.setPosition(center);
        box.setFillColor(sf::Color(50, 50, 50));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(sf::Color::White);
        window.draw(box);

        sf::Text txt;
        txt.setFont(font);
        txt.setCharacterSize(20);
        txt.setFillColor(sf::Color::White);
        
        std::string label = (state == STATE_RESIZE_WIDTH) ? "Enter New Width:" : "Enter New Height:";
        txt.setString(label);
        txt.setPosition(center.x - 130.f, center.y - 50.f);
        window.draw(txt);

        txt.setString(resizeBuffer + "_");
        txt.setFillColor(sf::Color::Yellow);
        txt.setPosition(center.x - 50.f, center.y);
        window.draw(txt);

        sf::Text hint;
        hint.setFont(font);
        hint.setCharacterSize(14);
        hint.setFillColor(sf::Color(200, 200, 200));
        hint.setString("Press Enter to Confirm, Esc to Cancel");
        hint.setPosition(center.x - 120.f, center.y + 40.f);
        window.draw(hint);
    }

    void drawHover(sf::RenderWindow& window) {
        unsigned x, y;
        if (getCellUnderMouse(window, x, y)) {
            sf::RectangleShape box;
            box.setPosition((float)(x * tileSize), (float)(y * tileSize));
            box.setSize({(float)tileSize, (float)tileSize});
            box.setFillColor(sf::Color(255, 255, 255, 30));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(sf::Color(255, 255, 255, 90));
            window.draw(box);
        }
    }

    bool getCellUnderMouse(sf::RenderWindow& window, unsigned& outX, unsigned& outY) {
        auto m = sf::Mouse::getPosition(window);
        if (m.x < 0 || m.y < 0 || m.x >= (int)paletteStartX) return false;
        int x = m.x / (int)tileSize;
        int y = m.y / (int)tileSize;
        if ((unsigned)x >= map.width || (unsigned)y >= map.height) return false;
        outX = x; outY = y;
        return true;
    }

    void paintAtMouse(sf::RenderWindow& window) {
        if (!palette) return;
        int selected = palette->getSelectedIndex();
        if (selected < 0) return;
        unsigned x, y;
        if (getCellUnderMouse(window, x, y)) {
            map.at(x, y).id = selected;
            map.at(x, y).type = currentType;
        }
    }

    void eraseAtMouse(sf::RenderWindow& window) {
        unsigned x, y;
        if (getCellUnderMouse(window, x, y)) {
            map.at(x, y).id = -1;
            map.at(x, y).type = EMPTY;
        }
    }

    void saveToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out) return;
        out << map.width << " " << map.height << "\n";
        for (unsigned y = 0; y < map.height; ++y) {
            for (unsigned x = 0; x < map.width; ++x) {
                EditorTile& t = map.at(x, y);
                if (t.id == -1) out << "-1,0";
                else out << t.id << "," << t.type;
                if (x < map.width - 1) out << " ";
            }
            out << "\n";
        }
        std::cout << "Saved " << filename << "\n";
    }

    void loadFromFile(const std::string& filename) {
        std::ifstream in(filename);
        if (!in) return;
        unsigned w, h;
        in >> w >> h;
        map.init(w, h);
        for (unsigned i = 0; i < map.tiles.size(); ++i) {
            int id, type;
            in >> id; in.ignore(1); in >> type;
            map.tiles[i].id = id;
            map.tiles[i].type = (id == -1) ? 0 : type;
        }
        std::cout << "Loaded " << filename << "\n";
    }
};

// ==========================
// MAIN
// ==========================
int main() {
    const unsigned WINDOW_W = 1100;
    const unsigned WINDOW_H = 700;
    const unsigned TILE_SIZE = 32;
    const float PALETTE_START_X = 700.f;

    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), "SFML Map Editor");
    window.setFramerateLimit(60);

    TilePalette palette;
    if (!palette.loadFromSheet("../assets/1 Tiles/FieldsTileset.png", TILE_SIZE)) {
        std::cout << "Warning: Tileset not found.\n";
    }
    palette.setLayout({PALETTE_START_X + 20.f, 20.f}, 4, 48.f);

    MapEditor editor(20, 18, TILE_SIZE, PALETTE_START_X);
    editor.setPalette(&palette);

    while (window.isOpen()) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
            editor.handleEvent(window, e);
        }

        window.clear(sf::Color(35, 35, 35));
        editor.draw(window);
        palette.draw(window);
        window.display();
    }
    return 0;
}