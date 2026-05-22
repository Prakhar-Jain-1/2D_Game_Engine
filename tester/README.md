
# SFML Map Editor

A standalone graphical tool for creating tile-based levels compatible with C++ SFML game engines. This editor allows you to visually paint tiles, assign collision logic types, resize maps dynamically, and save/load level data.

## Features

* **Visual Tile Selection:** Select tiles from the full `FieldsTile_01.png` through `FieldsTile_64.png` set, with `FieldsTilesetFull.png` as the runtime atlas.
* **Logic Assignment:** Assign gameplay types to tiles (Grass, Dirt, Water, Wall) for collision handling.
* **Dynamic Resizing:** Change the map width and height on the fly using a built-in UI dialog.
* **Visual Overlays:** View collision data with color-coded overlays (Red=Wall, Blue=Water).
* **GUI Interface:** Fully graphical user interface for tool selection—no console interaction required.

## Setup & Compilation

### Dependencies
* **C++17** (or newer)
* **SFML 2.5+** (Graphics, Window, System modules)
* **Assets:**
    * A font file named `arial.ttf` in the project root (or standard system fonts on Ubuntu).
    * Individual tile images at `../assets/1 Tiles/FieldsTile_01.png` through `FieldsTile_64.png`.
    * Runtime atlas image at `../assets/1 Tiles/FieldsTilesetFull.png`.

### Compilation (Linux/Ubuntu)
```bash
g++ Main.cpp -o map_editor -lsfml-graphics -lsfml-window -lsfml-system

```

### Usage

Run the executable from the folder containing your source code (so it can find the relative asset paths).

```bash
./map_editor

```

## Controls

| Key / Action | Function |
| --- | --- |
| **Left Click (Map)** | Paint the selected tile. |
| **Right Click (Map)** | Erase the tile (set to Empty). |
| **Left Click (Palette)** | Select a tile from the texture sheet. |
| **Scroll Wheel** | Scroll the tile palette up/down. |
| **S** | **Save** map to `../assets/maps/level1.map`. |
| **L** | **Load** map from `../assets/maps/level1.map`. |
| **C** | **Clear** the entire map. |
| **R** | Open **Resize** dialog. |
| **V** | Toggle **Visual Overlay** (debug colors). |
| **1 - 4** | Shortcut to select Logic Type (Grass, Dirt, Water, Wall). |

---

## File Formats

**Map File (`.map`)**
The editor saves files in a plain text format compatible with the game engine:

```text
WIDTH HEIGHT
ID,TYPE ID,TYPE ID,TYPE ...

```

New saves include optional metadata before the dimensions:

```text
# SimpleEngineMap 2
tileset assets/1 Tiles/FieldsTilesetFull.png
tile_size 32 32
WIDTH HEIGHT
ID,TYPE ID,TYPE ID,TYPE ...

```

* **ID:** The index of the sprite in the tileset (or -1 for empty).
* **TYPE:** The logic type (0=Empty, 1=Grass, 2=Dirt, 3=Water, 4=Wall).


---

### **How the Code Works**

The `Main.cpp` is a self-contained application. Here is a breakdown of its internal systems:

#### **1. The Button System (`class Button`)**
Since SFML doesn't have built-in buttons, this class handles the UI elements on the sidebar.
* **Structure:** It combines a `sf::RectangleShape` (the box) and `sf::Text` (the label).
* **Interaction:** The `isClicked()` function checks if the mouse coordinates are inside the box's bounds.

#### **2. The Palette System (`class TilePalette`)**
This manages the "Paint Palette" on the right side of the screen.
* **Loading:** It loads the individual `FieldsTile_01.png` through `FieldsTile_64.png` files, falling back to `FieldsTilesetFull.png` if needed.
* **Slicing:** The fallback spritesheet path cuts the atlas into small 32x32 squares (`sf::IntRect`), storing them as individual `TileAsset` objects.
* **Scrolling:** It tracks a `scroll` offset variable. When you scroll the mouse wheel, this offset changes, shifting the Y-position of all sprites in the `draw()` loop.

#### **3. The Map Data (`struct MapData`)**
This holds the raw data of the level.
* **Storage:** It uses a single 1D `std::vector<EditorTile>` to represent the 2D grid. We access a specific coordinate `(x, y)` using the formula `index = y * width + x`.
* **Resizing Logic:** When resizing, it creates a *new* vector with the new dimensions. It then loops through the *old* vector and copies the tiles over, preserving your work (as long as you don't shrink the map smaller than the existing tiles).

#### **4. The Editor Core (`class MapEditor`)**
This acts as the "Controller" for the application.
* **State Machine:** It uses an `enum EditorState` to switch between `STATE_EDITING` (normal painting) and `STATE_RESIZE_...` (typing numbers into the dialog).
* **Event Handling:**
    * **Mouse:** It checks if you clicked the Palette (to pick a tile), the Type Buttons (to pick logic), or the Map (to paint).
    * **Keyboard:** It handles shortcuts (S, L, V, R) and text input when the resize dialog is open.
* **Painting:** When you click the map, it takes the `selectedIndex` from the Palette and the `currentType` from the sidebar buttons and writes them into the `MapData` at the clicked grid cell.

#### **5. Saving & Loading**
* **Saving:** It loops through the `MapData` vector and writes `ID,TYPE` pairs to a text file. If a tile is erased (`ID == -1`), it writes `-1,0`.
* **Loading:** It reads the Width/Height headers first, resizes the internal map vector to match, and then parses the comma-separated values to restore the visual ID and logic Type.
