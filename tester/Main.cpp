#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <exception>
#include <iomanip>
#include <sstream>
#include <utility>

// ==========================
// Constants & Enums
// ==========================
const int TILE_SIZE = 32;
const char* FIELD_TILE_DIR = "../assets/1 Tiles";
const char* EDITOR_FULL_TILESET_PATH = "../assets/1 Tiles/FieldsTilesetFull.png";
const char* ENGINE_FULL_TILESET_PATH = "assets/1 Tiles/FieldsTilesetFull.png";
const char* EDITOR_MAP_PATH = "../assets/maps/level1.map";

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

std::string trim(const std::string& value) {
    const std::string whitespace = " \t\r\n";
    const std::size_t begin = value.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }

    const std::size_t end = value.find_last_not_of(whitespace);
    return value.substr(begin, end - begin + 1);
}

bool parseTileToken(const std::string& token, int& id, int& type) {
    const std::size_t separator = token.find(',');
    if (separator == std::string::npos) {
        return false;
    }

    try {
        id = std::stoi(token.substr(0, separator));
        type = std::stoi(token.substr(separator + 1));
    } catch (const std::exception&) {
        return false;
    }

    return type >= EMPTY && type <= WALL;
}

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
        shape.setOutlineColor(sf::Color(200, 200, 200));

        text.setFont(font);
        text.setString(label);
        text.setCharacterSize(14);
        text.setFillColor(sf::Color::White);
        
        sf::FloatRect textRect = text.getLocalBounds();
        text.setOrigin(textRect.left + textRect.width/2.0f, textRect.top + textRect.height/2.0f);
        text.setPosition(pos.x + size.x/2.0f, pos.y + size.y/2.0f);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
        window.draw(text);
    }

    bool isClicked(sf::Vector2f mousePos) {
        return shape.getGlobalBounds().contains(mousePos);
    }
    
    sf::Vector2f getPosition() const { return shape.getPosition(); }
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
    bool loadFromFieldTiles(const std::string& directory, unsigned tileSize) {
        tiles.clear();

        for (int i = 1; i <= 64; ++i) {
            std::ostringstream filename;
            filename << directory << "/FieldsTile_" << std::setw(2) << std::setfill('0') << i << ".png";

            TileAsset tile;
            tile.id = i - 1;

            if (!tile.texture.loadFromFile(filename.str())) {
                std::cout << "[ERROR] Failed to load field tile: " << filename.str() << "\n";
                tiles.clear();
                selectedIndex = -1;
                return false;
            }

            tile.texture.setSmooth(false);
            tiles.push_back(std::move(tile));
        }

        selectedIndex = tiles.empty() ? -1 : 0;
        return !tiles.empty();
    }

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
                t.texture.setSmooth(false);
                tiles.push_back(std::move(t));
            }
        }
        if (tiles.empty()) return false;
        selectedIndex = 0;
        return true;
    }

    void draw(sf::RenderWindow& window) {
        // Draw Palette Background
        sf::RectangleShape bg;
        bg.setPosition(pos.x, pos.y);
        bg.setSize({(float)(cols * (size + pad) - pad), 400.f}); // Fixed height area
        bg.setFillColor(sf::Color(40, 44, 52));
        bg.setOutlineColor(sf::Color(60, 64, 72));
        bg.setOutlineThickness(1.f);
        window.draw(bg);

        // Define a scissor area (simple bounds check)
        float topY = pos.y;
        float bottomY = pos.y + 400.f;

        for (int i = 0; i < (int)tiles.size(); i++) {
            sf::Vector2f tilePos = getTileDrawPos(i);
            tilePos.y -= scroll;

            // Simple clipping: don't draw if outside palette area
            if (tilePos.y < topY - size || tilePos.y > bottomY) continue;

            // Draw Tile
            sf::Sprite s;
            s.setTexture(tiles[i].texture);
            float scale = std::min(size / tiles[i].texture.getSize().x, size / tiles[i].texture.getSize().y);
            s.setScale(scale, scale);
            s.setPosition(tilePos);
            window.draw(s);

            // Selection Highlight
            if (i == selectedIndex) {
                sf::RectangleShape box;
                box.setPosition(tilePos);
                box.setSize({size, size});
                box.setFillColor(sf::Color::Transparent);
                box.setOutlineThickness(3.f);
                box.setOutlineColor(sf::Color::Cyan); // Neon Cyan for uniqueness
                window.draw(box);
            }
        }
    }

    bool handleClick(const sf::RenderWindow& window) {
        // Convert mouse to UI coordinates (Default View)
        sf::Vector2i mousePx = sf::Mouse::getPosition(window);
        sf::Vector2f mouse((float)mousePx.x, (float)mousePx.y);

        // Check if click is within palette bounds
        if (mouse.x < pos.x || mouse.y < pos.y || mouse.y > pos.y + 400.f) return false;

        for (int i = 0; i < (int)tiles.size(); i++) {
            sf::FloatRect r = getTileBounds(i);
            r.top -= scroll;
            
            // Adjust bounds check for clipping
            if (r.top < pos.y || r.top > pos.y + 350.f) continue;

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
        // Limit scroll (simplified)
        float maxScroll = ((tiles.size() + cols - 1) / cols) * (size + pad) - 300.f;
        if (maxScroll < 0) maxScroll = 0;
        if (scroll > maxScroll) scroll = maxScroll;
    }

    void setLayout(sf::Vector2f startPos, int columns, float cellSize) {
        pos = startPos; cols = columns; size = cellSize;
    }
    
    int getSelectedIndex() const { return selectedIndex; }
    
    const TileAsset* getTile(int index) const {
        if (index < 0 || index >= (int)tiles.size()) return nullptr;
        return &tiles[index];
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
        
        // OLD: tiles.resize(width * height);  <-- This was the bug
        
        // NEW: Force overwrite with default tiles (id=-1, type=0)
        tiles.assign(width * height, EditorTile()); 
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
    MapEditor(unsigned mapW, unsigned mapH, unsigned tileSize, float paletteStartX, const sf::Vector2u& windowSize)
        : tileSize(tileSize), paletteStartX(paletteStartX)
    {
        map.init(mapW, mapH);
        
        // Load Font
        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
                if (!font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf")) {
                    std::cout << "[ERROR] No fonts found.\n";
                }
            }
        }
        
        // Initialize UI Buttons
        float startX = paletteStartX + 40.f;
        float startY = 620.f; // Below palette
        float btnW = 80.f;
        float btnH = 30.f;
        float gap = 5.f;

        typeButtons.push_back(Button("Grass", font, {startX, startY}, {btnW, btnH}, sf::Color(40, 100, 40)));
        typeButtons.push_back(Button("Dirt", font, {startX + btnW + gap, startY}, {btnW, btnH}, sf::Color(100, 70, 20)));
        typeButtons.push_back(Button("Water", font, {startX, startY + btnH + gap}, {btnW, btnH}, sf::Color(20, 50, 120)));
        typeButtons.push_back(Button("Wall", font, {startX + btnW + gap, startY + btnH + gap}, {btnW, btnH}, sf::Color(100, 40, 40)));

        // Initialize Views
        // Map View: Covers the left side
        mapView.setSize(paletteStartX, (float)windowSize.y);
        mapView.setCenter(paletteStartX / 2.f, (float)windowSize.y / 2.f);
        mapView.setViewport(sf::FloatRect(0.f, 0.f, paletteStartX / (float)windowSize.x, 1.f));

        // UI View: Covers the whole window (default)
        uiView.setSize((float)windowSize.x, (float)windowSize.y);
        uiView.setCenter((float)windowSize.x / 2.f, (float)windowSize.y / 2.f);
        uiView.setViewport(sf::FloatRect(0.f, 0.f, 1.f, 1.f));
    }

    void setPalette(TilePalette* p) { palette = p; }

    void handleEvent(sf::RenderWindow& window, sf::Event& e) {
        // --- Resize Dialog Logic ---
        if (state != STATE_EDITING) {
            handleResizeInput(e);
            return;
        }

        // --- Shortcuts ---
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::S) saveToFile(EDITOR_MAP_PATH);
            if (e.key.code == sf::Keyboard::L) loadFromFile(EDITOR_MAP_PATH);
            if (e.key.code == sf::Keyboard::C) {
                map.init(map.width, map.height);
                
            }
            if (e.key.code == sf::Keyboard::Num1) currentType = GRASS;
            if (e.key.code == sf::Keyboard::Num2) currentType = DIRT;
            if (e.key.code == sf::Keyboard::Num3) currentType = WATER;
            if (e.key.code == sf::Keyboard::Num4) currentType = WALL;
            if (e.key.code == sf::Keyboard::R) {
                state = STATE_RESIZE_WIDTH;
                resizeBuffer = "";
            }
            if (e.key.code == sf::Keyboard::V) showOverlay = !showOverlay;
        }

        // --- Mouse Pan/Zoom (Map Only) ---
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Middle) {
            isPanning = true;
            lastMousePos = sf::Mouse::getPosition(window);
        }
        if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Middle) {
            isPanning = false;
        }
        if (e.type == sf::Event::MouseMoved && isPanning) {
            sf::Vector2i currentMousePos = sf::Mouse::getPosition(window);
            sf::Vector2f delta = window.mapPixelToCoords(lastMousePos, mapView) - window.mapPixelToCoords(currentMousePos, mapView);
            mapView.move(delta);
            lastMousePos = currentMousePos;
        }
        
        if (e.type == sf::Event::MouseWheelScrolled) {
            sf::Vector2i mPos = sf::Mouse::getPosition(window);
            
            // If mouse is on Map side -> Zoom
            if (mPos.x < paletteStartX) {
                if (e.mouseWheelScroll.delta > 0) mapView.zoom(0.9f);
                else mapView.zoom(1.1f);
            } 
            // If mouse is on Palette side -> Scroll Palette
            else if (palette) {
                palette->scrollBy(-e.mouseWheelScroll.delta * 30.f);
            }
        }

        // --- Clicks (Painting vs UI) ---
        if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2i mousePx = sf::Mouse::getPosition(window);
            
            // Check UI Click (Screen Space)
            if (mousePx.x >= (int)paletteStartX) {
                sf::Vector2f mouseUi = window.mapPixelToCoords(mousePx, uiView);
                if (typeButtons[0].isClicked(mouseUi)) currentType = GRASS;
                else if (typeButtons[1].isClicked(mouseUi)) currentType = DIRT;
                else if (typeButtons[2].isClicked(mouseUi)) currentType = WATER;
                else if (typeButtons[3].isClicked(mouseUi)) currentType = WALL;
                else if (palette) palette->handleClick(window);
            } 
            // Check Map Click (World Space)
            else if (e.mouseButton.button == sf::Mouse::Left) {
                paintAtMouse(window);
            }
            else if (e.mouseButton.button == sf::Mouse::Right) {
                eraseAtMouse(window);
            }
        }

        // Drag Painting
        if (e.type == sf::Event::MouseMoved) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
                if (sf::Mouse::getPosition(window).x < (int)paletteStartX) paintAtMouse(window);
            }
            if (sf::Mouse::isButtonPressed(sf::Mouse::Right)) eraseAtMouse(window);
        }
    }

    void draw(sf::RenderWindow& window) {
        // 1. Draw Map (Using Camera View)
        window.setView(mapView);
        drawMap(window);
        if (showOverlay) drawTypeOverlay(window);
        drawGrid(window);
        drawHover(window);

        // 2. Draw UI (Using Default View)
        window.setView(uiView);
        
        // Sidebar Background
        sf::RectangleShape sidebar;
        sidebar.setPosition(paletteStartX, 0.f);
        sidebar.setSize({(float)window.getSize().x - paletteStartX, (float)window.getSize().y});
        sidebar.setFillColor(sf::Color(30, 33, 40)); // Dark Blue-Grey
        window.draw(sidebar);
        
        drawDivider(window);

        if (palette) palette->draw(window); 
        drawUI(window);

        // 3. Modal Dialogs (On top of UI)
        if (state != STATE_EDITING) drawResizeDialog(window);
    }

private:
    MapData map;
    unsigned tileSize;
    TilePalette* palette = nullptr;
    float paletteStartX;
    sf::Font font;
    
    // View/Camera
    sf::View mapView;
    sf::View uiView;
    bool isPanning = false;
    sf::Vector2i lastMousePos;
    
    int currentType = GRASS;
    bool showOverlay = false;
    
    EditorState state = STATE_EDITING;
    std::string resizeBuffer;
    int newWidth = 0, newHeight = 0;

    std::vector<Button> typeButtons;

    // --- Logic Helpers ---
    void handleResizeInput(sf::Event& e) {
        if (e.type == sf::Event::TextEntered) {
            if (e.text.unicode >= '0' && e.text.unicode <= '9') {
                resizeBuffer += static_cast<char>(e.text.unicode);
            }
            else if (e.text.unicode == 8 && !resizeBuffer.empty()) resizeBuffer.pop_back();
        }
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Enter) {
                int val = resizeBuffer.empty() ? 0 : std::stoi(resizeBuffer);
                if (state == STATE_RESIZE_WIDTH) {
                    newWidth = val;
                    state = STATE_RESIZE_HEIGHT;
                    resizeBuffer = "";
                } else {
                    newHeight = val;
                    if (newWidth > 0 && newHeight > 0) map.resizeMap(newWidth, newHeight);
                    state = STATE_EDITING;
                }
            }
            if (e.key.code == sf::Keyboard::Escape) state = STATE_EDITING;
        }
    }

    void drawMap(sf::RenderWindow& window) {
        if (!palette) return;
        // Optimization: Could calculate visible range here, but for simplicity drawing all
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
        // Vertical
        for (unsigned x = 0; x <= map.width; x++) {
            lines.append(sf::Vertex({x * tileSize * 1.f, 0.f}, sf::Color(255, 255, 255, 30)));
            lines.append(sf::Vertex({x * tileSize * 1.f, mapHeightPx}, sf::Color(255, 255, 255, 30)));
        }
        // Horizontal
        for (unsigned y = 0; y <= map.height; y++) {
            lines.append(sf::Vertex({0.f, y * tileSize * 1.f}, sf::Color(255, 255, 255, 30)));
            lines.append(sf::Vertex({mapWidthPx, y * tileSize * 1.f}, sf::Color(255, 255, 255, 30)));
        }
        window.draw(lines);
    }

    void drawDivider(sf::RenderWindow& window) {
        sf::RectangleShape div;
        div.setPosition(paletteStartX, 0.f);
        div.setSize({4.f, (float)window.getSize().y});
        div.setFillColor(sf::Color(20, 20, 20));
        window.draw(div);
    }

    void drawUI(sf::RenderWindow& window) {
        // Draw Buttons
        for (auto& btn : typeButtons) btn.draw(window);

        // --- Current Selection Preview Panel ---
        float panelX = paletteStartX + 50.f;
        float panelY = 480.f; // Between palette and buttons
        
        // Panel BG
        sf::RectangleShape panelBg({180.f, 100.f});
        panelBg.setPosition(panelX, panelY);
        panelBg.setFillColor(sf::Color(20, 20, 25));
        panelBg.setOutlineThickness(1.f);
        panelBg.setOutlineColor(sf::Color::White);
        window.draw(panelBg);

        // Panel Title
        sf::Text title;
        title.setFont(font);
        title.setString("Current Selection");
        title.setCharacterSize(14);
        title.setPosition(panelX + 10.f, panelY + 5.f);
        window.draw(title);

        // Preview Tile (Big)
        if (palette) {
            const TileAsset* t = palette->getTile(palette->getSelectedIndex());
            if (t) {
                sf::Sprite s;
                s.setTexture(t->texture);
                s.setScale(2.f, 2.f); // 64x64 preview
                s.setPosition(panelX + 10.f, panelY + 30.f);
                window.draw(s);
            }
        }

        // Preview Type Text
        sf::Text typeTxt;
        typeTxt.setFont(font);
        typeTxt.setCharacterSize(14);
        typeTxt.setFillColor(sf::Color::Yellow);
        std::string tName = "Grass";
        if (currentType == DIRT) tName = "Dirt";
        if (currentType == WATER) tName = "Water";
        if (currentType == WALL) tName = "Wall";
        typeTxt.setString("Type: " + tName);
        typeTxt.setPosition(panelX + 80.f, panelY + 30.f);
        window.draw(typeTxt);

        // Button Highlight
        sf::RectangleShape highlight;
        highlight.setFillColor(sf::Color::Transparent);
        highlight.setOutlineColor(sf::Color::Cyan);
        highlight.setOutlineThickness(2);
        int idx = 0;
        if (currentType == DIRT) idx = 1;
        if (currentType == WATER) idx = 2;
        if (currentType == WALL) idx = 3;
        sf::Vector2f pos = typeButtons[idx].getPosition();
        highlight.setPosition(pos);
        highlight.setSize({80.f, 30.f});
        window.draw(highlight);

        // Status Bar
        sf::Text status;
        status.setFont(font);
        status.setCharacterSize(14);
        status.setFillColor(sf::Color(150, 150, 150));
        status.setPosition(10.f, window.getSize().y - 20.f);
        status.setString("Controls: Middle Mouse Drag to Pan | Scroll to Zoom | 'R' Resize | 'S' Save");
        // We draw status in UI view, but position it relative to window bottom.
        // Since UI View matches Window Size, this works.
        // Wait, the status text should be on the sidebar or overlay? 
        // Let's put it on the map overlay bottom-left.
        window.setView(uiView); // Ensure we are in UI view
        window.draw(status);
    }

    void drawResizeDialog(sf::RenderWindow& window) {
        sf::RectangleShape overlay({(float)window.getSize().x, (float)window.getSize().y});
        overlay.setFillColor(sf::Color(0, 0, 0, 200));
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
    }

    void drawHover(sf::RenderWindow& window) {
        unsigned x, y;
        if (getCellUnderMouse(window, x, y)) {
            sf::RectangleShape box;
            box.setPosition((float)(x * tileSize), (float)(y * tileSize));
            box.setSize({(float)tileSize, (float)tileSize});
            box.setFillColor(sf::Color(255, 255, 255, 50));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(sf::Color::Cyan);
            window.draw(box);
        }
    }

    bool getCellUnderMouse(sf::RenderWindow& window, unsigned& outX, unsigned& outY) {
        // IMPORTANT: Convert Screen Pixel -> World Coordinate using mapView
        sf::Vector2i mousePx = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePx, mapView);

        int x = std::floor(mouseWorld.x / tileSize);
        int y = std::floor(mouseWorld.y / tileSize);

        if (x < 0 || y < 0) return false;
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
        out << "# SimpleEngineMap 2\n";
        out << "tileset " << ENGINE_FULL_TILESET_PATH << "\n";
        out << "tile_size " << tileSize << " " << tileSize << "\n";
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

        unsigned w = 0;
        unsigned h = 0;
        bool foundDimensions = false;
        std::vector<std::string> tileLines;
        std::string line;

        while (std::getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') {
                continue;
            }

            if (!foundDimensions && line.rfind("tileset ", 0) == 0) {
                continue;
            }

            if (!foundDimensions && line.rfind("tile_size ", 0) == 0) {
                continue;
            }

            if (!foundDimensions) {
                std::istringstream dimensions(line);
                if (!(dimensions >> w >> h) || w == 0 || h == 0) {
                    std::cout << "[ERROR] Invalid map dimensions in " << filename << "\n";
                    return;
                }
                foundDimensions = true;
            } else {
                tileLines.push_back(line);
            }
        }

        if (!foundDimensions) {
            std::cout << "[ERROR] Missing map dimensions in " << filename << "\n";
            return;
        }

        MapData loadedMap;
        loadedMap.init(w, h);
        std::size_t tileIndex = 0;

        for (const std::string& tileLine : tileLines) {
            std::istringstream input(tileLine);
            std::string token;

            while (input >> token) {
                if (tileIndex >= loadedMap.tiles.size()) {
                    std::cout << "[ERROR] Too many tile entries in " << filename << "\n";
                    return;
                }

                int id = -1;
                int type = EMPTY;
                if (!parseTileToken(token, id, type)) {
                    std::cout << "[ERROR] Invalid tile entry in " << filename << "\n";
                    return;
                }

                loadedMap.tiles[tileIndex].id = id;
                loadedMap.tiles[tileIndex].type = (id == -1) ? EMPTY : type;
                ++tileIndex;
            }
        }

        if (tileIndex != loadedMap.tiles.size()) {
            std::cout << "[ERROR] Expected " << loadedMap.tiles.size() << " tiles but found " << tileIndex << " in " << filename << "\n";
            return;
        }

        map = std::move(loadedMap);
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
    // Map editor area takes up 75% of screen, UI takes rest
    const float PALETTE_START_X = 800.f;

    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), "SFML Map Editor");
    window.setFramerateLimit(60);

    TilePalette palette;
    if (!palette.loadFromFieldTiles(FIELD_TILE_DIR, TILE_SIZE) &&
        !palette.loadFromSheet(EDITOR_FULL_TILESET_PATH, TILE_SIZE)) {
        std::cout << "Warning: Tileset not found.\n";
    }
    // Setup Palette Layout
    palette.setLayout({PALETTE_START_X + 20.f, 20.f}, 4, 48.f);

    MapEditor editor(40, 40, TILE_SIZE, PALETTE_START_X, window.getSize());
    editor.setPalette(&palette);

    while (window.isOpen()) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
            // Handle resizing of window properly
            if (e.type == sf::Event::Resized) {
               sf::FloatRect visibleArea(0, 0, e.size.width, e.size.height);
               window.setView(sf::View(visibleArea));
               // Note: Real production code should update map/ui views here
            }
            editor.handleEvent(window, e);
        }

        window.clear(sf::Color(15, 15, 18)); // Very dark background
        editor.draw(window);
        window.display();
    }
    return 0;
}
