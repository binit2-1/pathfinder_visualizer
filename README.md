# Interactive Shortest Path Visualizer

An SFML visualizer for common pathfinding algorithms:

- Breadth-first Search (BFS)
- Depth-first Search (DFS)
- Dijkstra
- A*
- Floyd-Warshall

The app lets you draw walls, move the start and target nodes, choose an algorithm, adjust animation speed, and watch the visited cells plus reconstructed path. It is inspired by the interaction model of https://clementmihailescu.github.io/Pathfinding-Visualizer/ while keeping this implementation original and focused on syllabus algorithms.

## Prerequisites

Install SFML development headers and libraries.

Fedora:

```bash
sudo dnf install -y SFML-devel
```

Ubuntu/Debian:

```bash
sudo apt-get install libsfml-dev
```

## Build

```bash
make
```

Equivalent manual command:

```bash
g++ pathfinder.cpp src/Algorithms.cpp src/Button.cpp src/Grid.cpp src/Visualizer.cpp \
  -o pathfinder -std=c++11 -O2 -Iinclude \
  -lsfml-graphics -lsfml-window -lsfml-system
```

## Run

```bash
./pathfinder
```

## Controls

- Left click and drag on the grid to draw or erase walls.
- Right click and drag to erase walls.
- Click and drag the green `S` or red `T` cell to move start or target.
- Use `Visualize` to simulate the selected algorithm.
- Use `Compare All` to simulate BFS, DFS, Dijkstra, A*, and Floyd-Warshall side by side with separate timers.
- Use `Pause`, `Resume`, or `Step` to inspect the simulation.
- Use `Clear Path`, `Clear Walls`, `Clear Board`, or `Random Maze` to reset the workspace.
- Use `Fullscreen` or press `F11` to switch between windowed and fullscreen mode.
- Keyboard shortcuts: `Space` visualize/pause, `A` compare all, `C` clear path, `F11` fullscreen, `1` BFS, `2` DFS, `3` Dijkstra, `4` A*, `5` Floyd-Warshall, `Esc` quit.

## Project Structure

```text
pathfinder.cpp          Entry point
include/Types.hpp      Shared data types
include/Grid.hpp       Grid model
include/Algorithms.hpp Algorithm interface
include/Button.hpp     UI button component
include/Visualizer.hpp SFML visualizer app
src/Grid.cpp           Grid state and wall editing
src/Algorithms.cpp     BFS, DFS, Dijkstra, A*, Floyd-Warshall
src/Button.cpp         Button rendering and hit testing
src/Visualizer.cpp     UI, animation, timer, and event loop
```

## Note on Floyd-Warshall

Floyd-Warshall is an all-pairs shortest path algorithm with `O(V^3)` time complexity. The visualizer runs it on the current grid graph and shows each open cell as it is considered as an intermediate node, then traces the start-to-target route.

## Note on A*

A* uses Manhattan distance as its heuristic, which matches the four-direction, unit-cost grid used by the visualizer.
