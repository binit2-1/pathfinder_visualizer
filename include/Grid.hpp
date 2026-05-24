#ifndef GRID_HPP
#define GRID_HPP

#include "Types.hpp"

class Grid {
public:
    Grid(int rows, int cols);

    int rows() const;
    int cols() const;
    int size() const;

    bool inBounds(const Coord& cell) const;
    bool isWall(const Coord& cell) const;
    bool isEndpoint(const Coord& cell) const;

    void setWall(const Coord& cell, bool wall);
    void toggleWall(const Coord& cell);
    void clearWalls();
    void clearBoard();
    void randomWalls(unsigned int seed, int densityPercent);

    Coord start() const;
    Coord target() const;
    bool setStart(const Coord& cell);
    bool setTarget(const Coord& cell);

    int index(const Coord& cell) const;
    Coord coordFromIndex(int index) const;
    GridSnapshot snapshot() const;

private:
    int rows_;
    int cols_;
    Coord start_;
    Coord target_;
    std::vector<unsigned char> walls_;
};

#endif
