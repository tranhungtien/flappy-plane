# Flappy Plane

A Flappy Bird-inspired game built with C++ and Raylib.

## Gameplay
Tap to fly your plane through rocky obstacles. 
The longer you survive, the faster it gets!

## Controls
- **Left Click / Tap** — fly up

## Scoring
| Medal | Score |
|-------|-------|
| 🥉 Bronze | 10+ |
| 🥈 Silver | 20+ |
| 🥇 Gold | 30+ |

## How to Build
```bash
cmake -B build -G "MinGW Makefiles"
cmake --build build
.\build\flappy-plane.exe
```

## Tech Stack
- C++17
- [Raylib 5.5](https://github.com/raysan5/raylib)
- CMake + FetchContent
