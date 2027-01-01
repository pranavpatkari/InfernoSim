# InfernoSim

A fire-rescue robot simulator in C++17 and Qt 6. The robot finds its way through a burning building, picks up victims and carries them to an exit while fire and smoke spread.

## Features

- **Pathfinding:** A-Star, Dijkstra, BFS, DFS and IDDFS. Reset restores the same map, so you can try another algorithm on it.
- **Spreading fire and smoke**, with smoke detectors that light up when danger is near.
- **Battery and water:** the robot recharges, refills and puts out fires. It can be destroyed if it runs out of water in a fire.
- **Random maps**, checked so that victims, stations and exits can be reached. You can also paint your own.

## Build and run

Needs CMake 3.16+, a C++17 compiler and Qt 6 Widgets.

    # Arch: sudo pacman -S cmake qt6-base
    # Ubuntu/Debian: sudo apt install cmake g++ qt6-base-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    ./build/InfernoSim

Press **Play / Pause** to run, **Step** to move one tick, **Reset** to restart the same map, and **Generate Map** for a new one.

## Tests

The tests do not need Qt. Change the name to run `test_mapgen` or `test_systems`:

    g++ -std=c++17 -Isrc -o test_algorithms tests/test_algorithms.cpp src/core/*.cpp src/algorithms/*.cpp src/simulation/*.cpp
    ./test_algorithms

## Notes

`docs/` has the development notes for each of the four phases.
