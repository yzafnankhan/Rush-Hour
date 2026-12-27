# Rush-Hour

A 2D C++/OpenGL arcade game where you drift a car around *Bad Ice Cream*-style ice blocks, grab double-point golden food, boost out of tight corners, and try not to get cornered by wall-turning chasers or a big enemy that alternates between calm wandering and full-speed rage.

## Developers

- **Afnan Ahmad Khan**
- **Ursham Wahab**

## Features

- **Ice Maze & Car Physics**: Grid-style ice walls, smaller blocks, outer boundaries, momentum, friction, wall bouncing, and a cooldown boost.
- **Enemy AI**: Two faster small chasers with turn memory plus a large enemy that switches between 6-second rage chases and 5-second calm wandering.
- **Scoring & Pickups**: 15 points per food, with every 5th pickup spawning as a Golden Food worth 2x points (30). Reach **150** points to win.
- **Lives & End Screen**: 3 lives, HUD status indicators, and a win/game-over screen with Restart and Exit options.

## Controls

| Action | Input |
| :--- | :--- |
| Drive | Arrow keys |
| Boost (+2 pts, cooldown) | `B`, `Space`, or Right-Click |
| Restart | `R` or **Restart** button on end screen |
| Exit | `Esc` or **Exit** button on end screen |
| Move pickup (debug/playtest) | Left-Click in-game |

## Building & Running

This project uses OpenGL/GLUT and expects a local `util.h` drawing helper (as referenced in `game.cpp`). Exact build flags depend on your OS and compiler setup.

```bash
# Example (adjust include/link flags for your environment)
g++ game.cpp -lGL -lGLU -lglut -o rush_hour
./rush_hour
```
````[cite: 1]
