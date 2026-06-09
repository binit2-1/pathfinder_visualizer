#include "Algorithms.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <limits>
#include <queue>
#include <stack>
#include <utility>

namespace {
    const int INF = 1000000000;
    const int DR[4] = {-1, 0, 1, 0};
    const int DC[4] = {0, 1, 0, -1};

    int indexToRow(const GridSnapshot& grid, int index) {
        return index / grid.cols;
    }

    int indexToCol(const GridSnapshot& grid, int index) {
        return index % grid.cols;
    }

    Coord coordFromIndex(const GridSnapshot& grid, int index) {
        return Coord(indexToRow(grid, index), indexToCol(grid, index));
    }

    bool canVisit(const GridSnapshot& grid, int row, int col) {
        return grid.inBounds(row, col) && !grid.isWall(row, col);
    }

    int absDiff(int lhs, int rhs) {
        return lhs > rhs ? lhs - rhs : rhs - lhs;
    }

    int manhattanDistance(const GridSnapshot& grid, int from, int to) {
        return absDiff(indexToRow(grid, from), indexToRow(grid, to)) +
               absDiff(indexToCol(grid, from), indexToCol(grid, to));
    }

    std::vector<Coord> reconstructPath(const GridSnapshot& grid,
                                       const std::vector<int>& parent) {
        const int source = grid.index(grid.start);
        const int target = grid.index(grid.target);
        std::vector<Coord> path;

        if (source == target) {
            path.push_back(grid.start);
            return path;
        }

        if (target < 0 || target >= static_cast<int>(parent.size()) || parent[target] == -1) {
            return path;
        }

        int current = target;
        while (current != -1) {
            path.push_back(coordFromIndex(grid, current));
            if (current == source) {
                break;
            }
            current = parent[current];
        }

        if (path.empty() || path.back() != grid.start) {
            path.clear();
            return path;
        }

        std::reverse(path.begin(), path.end());
        return path;
    }

    SearchResult makeResult(AlgorithmType algorithm) {
        SearchResult result;
        result.algorithm = algorithm;
        result.name = Algorithms::name(algorithm);
        result.found = false;
        result.pathCost = 0;
        return result;
    }

    SearchResult runBfs(const GridSnapshot& grid) {
        SearchResult result = makeResult(AlgorithmType::Bfs);
        const int total = grid.rows * grid.cols;
        const int source = grid.index(grid.start);
        const int target = grid.index(grid.target);

        std::vector<unsigned char> seen(total, 0);
        std::vector<int> parent(total, -1);
        std::queue<int> queue;

        seen[source] = 1;
        queue.push(source);

        while (!queue.empty()) {
            int current = queue.front();
            queue.pop();
            result.visited.push_back(coordFromIndex(grid, current));

            if (current == target) {
                result.found = true;
                break;
            }

            int row = indexToRow(grid, current);
            int col = indexToCol(grid, current);
            for (int i = 0; i < 4; ++i) {
                int nextRow = row + DR[i];
                int nextCol = col + DC[i];
                if (!canVisit(grid, nextRow, nextCol)) {
                    continue;
                }
                int next = grid.index(nextRow, nextCol);
                if (seen[next]) {
                    continue;
                }
                seen[next] = 1;
                parent[next] = current;
                queue.push(next);
            }
        }

        result.path = reconstructPath(grid, parent);
        result.found = !result.path.empty();
        result.pathCost = result.found ? static_cast<int>(result.path.size()) - 1 : 0;
        result.message = result.found ? "BFS found the shortest unweighted path."
                                      : "BFS could not reach the target.";
        return result;
    }

    SearchResult runDfs(const GridSnapshot& grid) {
        SearchResult result = makeResult(AlgorithmType::Dfs);
        const int total = grid.rows * grid.cols;
        const int source = grid.index(grid.start);
        const int target = grid.index(grid.target);

        std::vector<unsigned char> seen(total, 0);
        std::vector<int> parent(total, -1);
        std::stack<int> stack;

        seen[source] = 1;
        stack.push(source);

        while (!stack.empty()) {
            int current = stack.top();
            stack.pop();
            result.visited.push_back(coordFromIndex(grid, current));

            if (current == target) {
                result.found = true;
                break;
            }

            int row = indexToRow(grid, current);
            int col = indexToCol(grid, current);
            for (int i = 3; i >= 0; --i) {
                int nextRow = row + DR[i];
                int nextCol = col + DC[i];
                if (!canVisit(grid, nextRow, nextCol)) {
                    continue;
                }
                int next = grid.index(nextRow, nextCol);
                if (seen[next]) {
                    continue;
                }
                seen[next] = 1;
                parent[next] = current;
                stack.push(next);
            }
        }

        result.path = reconstructPath(grid, parent);
        result.found = !result.path.empty();
        result.pathCost = result.found ? static_cast<int>(result.path.size()) - 1 : 0;
        result.message = result.found ? "DFS reached the target. The path is not guaranteed shortest."
                                      : "DFS could not reach the target.";
        return result;
    }

    SearchResult runDijkstra(const GridSnapshot& grid) {
        SearchResult result = makeResult(AlgorithmType::Dijkstra);
        const int total = grid.rows * grid.cols;
        const int source = grid.index(grid.start);
        const int target = grid.index(grid.target);

        typedef std::pair<int, int> QueueItem;
        std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem> > queue;
        std::vector<int> distance(total, INF);
        std::vector<int> parent(total, -1);
        std::vector<unsigned char> settled(total, 0);

        distance[source] = 0;
        queue.push(QueueItem(0, source));

        while (!queue.empty()) {
            QueueItem item = queue.top();
            queue.pop();
            int current = item.second;

            if (settled[current]) {
                continue;
            }
            settled[current] = 1;
            result.visited.push_back(coordFromIndex(grid, current));

            if (current == target) {
                result.found = true;
                break;
            }

            int row = indexToRow(grid, current);
            int col = indexToCol(grid, current);
            for (int i = 0; i < 4; ++i) {
                int nextRow = row + DR[i];
                int nextCol = col + DC[i];
                if (!canVisit(grid, nextRow, nextCol)) {
                    continue;
                }

                int next = grid.index(nextRow, nextCol);
                int candidate = distance[current] + 1;
                if (candidate < distance[next]) {
                    distance[next] = candidate;
                    parent[next] = current;
                    queue.push(QueueItem(candidate, next));
                }
            }
        }

        result.path = reconstructPath(grid, parent);
        result.found = !result.path.empty();
        result.pathCost = result.found ? distance[target] : 0;
        result.message = result.found ? "Dijkstra found the minimum-cost path."
                                      : "Dijkstra could not reach the target.";
        return result;
    }

    SearchResult runAStar(const GridSnapshot& grid) {
        SearchResult result = makeResult(AlgorithmType::AStar);
        const int total = grid.rows * grid.cols;
        const int source = grid.index(grid.start);
        const int target = grid.index(grid.target);

        typedef std::pair<std::pair<int, int>, int> QueueItem;
        std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem> > queue;
        std::vector<int> distance(total, INF);
        std::vector<int> parent(total, -1);
        std::vector<unsigned char> closed(total, 0);

        distance[source] = 0;
        int initialHeuristic = manhattanDistance(grid, source, target);
        queue.push(QueueItem(std::make_pair(initialHeuristic, initialHeuristic), source));

        while (!queue.empty()) {
            QueueItem item = queue.top();
            queue.pop();
            int current = item.second;

            if (closed[current]) {
                continue;
            }
            closed[current] = 1;
            result.visited.push_back(coordFromIndex(grid, current));

            if (current == target) {
                result.found = true;
                break;
            }

            int row = indexToRow(grid, current);
            int col = indexToCol(grid, current);
            for (int i = 0; i < 4; ++i) {
                int nextRow = row + DR[i];
                int nextCol = col + DC[i];
                if (!canVisit(grid, nextRow, nextCol)) {
                    continue;
                }

                int next = grid.index(nextRow, nextCol);
                int candidate = distance[current] + 1;
                if (candidate < distance[next]) {
                    distance[next] = candidate;
                    parent[next] = current;
                    int heuristic = manhattanDistance(grid, next, target);
                    queue.push(QueueItem(std::make_pair(candidate + heuristic, heuristic), next));
                }
            }
        }

        result.path = reconstructPath(grid, parent);
        result.found = !result.path.empty();
        result.pathCost = result.found ? distance[target] : 0;
        result.message = result.found ? "A* found the shortest path using Manhattan distance."
                                      : "A* could not reach the target.";
        return result;
    }

    SearchResult runFloydWarshall(const GridSnapshot& grid) {
        SearchResult result = makeResult(AlgorithmType::FloydWarshall);
        const int total = grid.rows * grid.cols;
        const int maxNodes = 520;

        std::vector<int> nodeForCell(total, -1);
        std::vector<Coord> cells;
        cells.reserve(total);

        for (int row = 0; row < grid.rows; ++row) {
            for (int col = 0; col < grid.cols; ++col) {
                if (grid.isWall(row, col)) {
                    continue;
                }
                int cellIndex = grid.index(row, col);
                nodeForCell[cellIndex] = static_cast<int>(cells.size());
                cells.push_back(Coord(row, col));
            }
        }

        const int n = static_cast<int>(cells.size());
        if (n > maxNodes) {
            result.message = "Floyd-Warshall is O(V^3). Use fewer open cells for this mode.";
            return result;
        }

        const int source = nodeForCell[grid.index(grid.start)];
        const int target = nodeForCell[grid.index(grid.target)];
        if (source == -1 || target == -1) {
            result.message = "Start or target is blocked.";
            return result;
        }

        std::vector<int> distance(n * n, INF);
        std::vector<int> next(n * n, -1);

        for (int i = 0; i < n; ++i) {
            distance[i * n + i] = 0;
            next[i * n + i] = i;
        }

        for (int i = 0; i < n; ++i) {
            Coord cell = cells[i];
            for (int d = 0; d < 4; ++d) {
                int nextRow = cell.row + DR[d];
                int nextCol = cell.col + DC[d];
                if (!canVisit(grid, nextRow, nextCol)) {
                    continue;
                }
                int neighbor = nodeForCell[grid.index(nextRow, nextCol)];
                if (neighbor != -1) {
                    distance[i * n + neighbor] = 1;
                    next[i * n + neighbor] = neighbor;
                }
            }
        }

        for (int k = 0; k < n; ++k) {
            result.visited.push_back(cells[k]);
            for (int i = 0; i < n; ++i) {
                int ik = distance[i * n + k];
                if (ik == INF) {
                    continue;
                }
                for (int j = 0; j < n; ++j) {
                    int kj = distance[k * n + j];
                    if (kj == INF) {
                        continue;
                    }
                    int candidate = ik + kj;
                    if (candidate < distance[i * n + j]) {
                        distance[i * n + j] = candidate;
                        next[i * n + j] = next[i * n + k];
                    }
                }
            }
        }

        if (next[source * n + target] == -1) {
            result.message = "Floyd-Warshall could not reach the target.";
            return result;
        }

        int current = source;
        result.path.push_back(cells[current]);
        while (current != target) {
            current = next[current * n + target];
            if (current == -1) {
                result.path.clear();
                result.message = "Floyd-Warshall path reconstruction failed.";
                return result;
            }
            result.path.push_back(cells[current]);
        }

        result.found = true;
        result.pathCost = distance[source * n + target];
        result.message = "Floyd-Warshall computed all-pairs paths, then traced start to target.";
        return result;
    }
}

namespace Algorithms {
    std::string name(AlgorithmType algorithm) {
        switch (algorithm) {
            case AlgorithmType::Bfs:
                return "Breadth-first Search";
            case AlgorithmType::Dfs:
                return "Depth-first Search";
            case AlgorithmType::Dijkstra:
                return "Dijkstra";
            case AlgorithmType::AStar:
                return "A* Search";
            case AlgorithmType::FloydWarshall:
                return "Floyd-Warshall";
        }
        return "Unknown";
    }

    SearchResult run(AlgorithmType algorithm, const GridSnapshot& grid) {
        std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
        SearchResult result;

        switch (algorithm) {
            case AlgorithmType::Bfs:
                result = runBfs(grid);
                break;
            case AlgorithmType::Dfs:
                result = runDfs(grid);
                break;
            case AlgorithmType::Dijkstra:
                result = runDijkstra(grid);
                break;
            case AlgorithmType::AStar:
                result = runAStar(grid);
                break;
            case AlgorithmType::FloydWarshall:
                result = runFloydWarshall(grid);
                break;
        }

        std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
        result.computeMs = std::chrono::duration<double, std::milli>(end - start).count();
        return result;
    }
}
