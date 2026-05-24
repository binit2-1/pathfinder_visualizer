#ifndef TYPES_HPP
#define TYPES_HPP

#include <string>
#include <vector>

enum class AlgorithmType {
    Bfs,
    Dfs,
    AStar,
    Dijkstra,
    FloydWarshall
};

struct Coord {
    int row;
    int col;

    Coord() : row(0), col(0) {}
    Coord(int r, int c) : row(r), col(c) {}
};

inline bool operator==(const Coord& lhs, const Coord& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Coord& lhs, const Coord& rhs) {
    return !(lhs == rhs);
}

struct GridSnapshot {
    int rows;
    int cols;
    Coord start;
    Coord target;
    std::vector<unsigned char> walls;

    int index(int row, int col) const {
        return row * cols + col;
    }

    int index(const Coord& cell) const {
        return index(cell.row, cell.col);
    }

    bool inBounds(int row, int col) const {
        return row >= 0 && row < rows && col >= 0 && col < cols;
    }

    bool isWall(int row, int col) const {
        return walls[index(row, col)] != 0;
    }
};

struct SearchResult {
    AlgorithmType algorithm;
    std::string name;
    bool found;
    int pathCost;
    double computeMs;
    std::string message;
    std::vector<Coord> visited;
    std::vector<Coord> path;

    SearchResult()
        : algorithm(AlgorithmType::Bfs),
          found(false),
          pathCost(0),
          computeMs(0.0) {}
};

#endif
