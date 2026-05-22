# 2D Game Engine

A small C++17/SFML 2D engine prototype with a tile-map renderer, map loading, tile collision rules, a grid-moving player, camera following, and a standalone map editor.

## Current Features

- SFML window, update loop, and renderer.
- Tile maps loaded from plain-text `.map` files with optional tileset metadata.
- Tile logic types for empty, grass, dirt, water, and wall tiles.
- Grid-based player movement with `WASD` or arrow keys.
- Collision checks against map bounds and tile types.
- Camera that follows the player and clamps to the loaded map.
- Standalone SFML map editor under `tester/`.

## Requirements

- C++17 compiler
- CMake 3.10+
- SFML 2.5+

On Ubuntu/Debian:

```bash
sudo apt install build-essential cmake libsfml-dev
```

## Build And Run

From the repo root:

```bash
./build.sh
./run.sh
```

The runtime expects these paths to exist relative to the repo root:

- `assets/1 Tiles/FieldsTilesetFull.png`
- `assets/1 Tiles/FieldsTile_01.png` through `FieldsTile_64.png` for the editor palette
- `assets/maps/level1.map`
- `images/red.png`

## Controls

- `WASD` or arrow keys: move one tile at a time.
- Window close button: quit.

## Map Format

Map files are plain text:

```text
tileset assets/1 Tiles/FieldsTilesetFull.png
tile_size 32 32
WIDTH HEIGHT
ID,TYPE ID,TYPE ID,TYPE ...
```

- `ID` is the tile index in the tileset, or `-1` for an empty visual tile.
- `TYPE` is the gameplay type: `0=Empty`, `1=Grass`, `2=Dirt`, `3=Water`, `4=Wall`.
- Older maps without `tileset` and `tile_size` lines still load; they default to `assets/1 Tiles/FieldsTilesetFull.png` and `32x32` tiles.

## Map Editor

The standalone editor source lives at `tester/Main.cpp`. To build it manually:

```bash
cd tester
g++ Main.cpp -o map_editor -lsfml-graphics -lsfml-window -lsfml-system
./map_editor
```

See `tester/README.md` for editor controls and details.

## Next Engine Milestones

1. Add an asset/resource manager so textures and fonts are loaded once and shared safely.
2. Split gameplay into scenes or states: title, gameplay, pause, editor/debug.
3. Add an input action layer so gameplay code asks for actions instead of raw keys.
4. Introduce entities/components for player, objects, enemies, projectiles, and triggers.
5. Add sprite animation and directional player state.
6. Add audio, debug overlays, and simple save/load for game state.
