# Orange Cat Platformer

A premium-feel 2D platformer built in C++ with SDL2. It features a stylish orange cat hero, cartoon dog villains, smooth animations, parallax backgrounds, and low-memory procedural visuals. The entire art + audio set is generated at runtime to keep storage tiny and performance smooth.

## Project Structure

```
.
├── CMakeLists.txt
├── README.md
├── src
│   ├── main.cpp
│   └── game
│       ├── Assets.cpp      # Procedural sprite atlas + backgrounds
│       ├── Assets.h
│       ├── Audio.cpp       # Procedural music + SFX
│       ├── Audio.h
│       ├── Entities.h      # Player/enemy/collectable data
│       ├── Game.cpp        # Game loop + interactions
│       ├── Game.h
│       ├── Level.cpp       # Level layout + parsing
│       ├── Level.h
│       ├── Systems.cpp     # Physics/AI/Rendering systems
│       ├── Systems.h
│       └── Types.h
└── build                  # CMake build output (generated)
```

## Tech Stack

*   **Core:** C++17
*   **Rendering & Input:** SDL2 (hardware accelerated)
*   **Audio:** SDL2 audio subsystem (procedural waveforms)
*   **Build System:** CMake

## Features

*   **Smooth Movement:** Tuned acceleration, variable jump height, and responsive air control.
*   **Enemy AI:** Patrol dogs and charger dogs with simple, smart behaviors.
*   **Jump-to-Defeat:** Stomp enemies to defeat them.
*   **Coins & Power-ups:** Collect coins, checkpoints, and a double-jump power-up.
*   **Level Progression:** Multiple hand-designed levels with parallax backgrounds.
*   **Premium Visuals:** Soft shading, highlights, and clean proportions (no pixel art).
*   **Low Memory Footprint:** Runtime sprite atlas + procedural backgrounds/audio.

## Architecture Overview

The game is structured with a clear separation between loop, physics, rendering, AI, and assets:

*   **Game Loop:** Fixed timestep for stable movement.
*   **Physics:** Tile-based collisions, coyote time, jump buffering.
*   **AI System:** Patrol + charge logic with cliff/wall detection.
*   **Rendering:** Parallax layers, sprite atlas reuse, soft shadows.
*   **Audio:** Procedural SFX + ambient level pads (no external files).

## How to Run

1.  **Install SDL2 (macOS/Homebrew):**
    ```bash
    brew install sdl2
    ```

2.  **Build:**
    ```bash
    cmake -S . -B build
    cmake --build build
    ```

3.  **Run:**
    ```bash
    ./build/CatPlatformer
    ```

## Controls

*   **Move:** `A` / `D` or Arrow keys  
*   **Jump:** `Space` / `W` / Up Arrow  
*   **Restart:** `R`  
*   **Quit:** `Esc`  

## Optimization Notes

*   Sprite reuse via a single atlas texture.
*   Object pools for enemies/coins/power-ups.
*   Parallax layers rendered from small procedural textures.
*   No heavy textures or large assets.

## Level Format

Levels are simple ASCII grids parsed at runtime:

*   `#` = solid block  
*   `-` = one-way platform  
*   `P` = player spawn  
*   `E` = patrol dog  
*   `D` = charger dog  
*   `C` = coin  
*   `U` = power-up  
*   `K` = checkpoint  
*   `G` = goal  

This makes it easy to add new levels quickly.
