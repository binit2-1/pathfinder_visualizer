#include "Grid.hpp"

#include <algorithm>
#include <cstdlib>

Grid::Grid(int rows, int cols)
    : rows_(rows),
      cols_(cols),
      start_(rows / 2, cols / 5),
      target_(rows / 2, cols - cols / 5 - 1),
      walls_(rows * cols, 0) {}

int Grid::rows() const {
    return rows_;
}

int Grid::cols() const {
    return cols_;
}

int Grid::size() const {
    return rows_ * cols_;
}

bool Grid::inBounds(const Coord& cell) const {
    return cell.row >= 0 && cell.row < rows_ && cell.col >= 0 && cell.col < cols_;
}

bool Grid::isWall(const Coord& cell) const {
    if (!inBounds(cell)) {
        return false;
    }
    return walls_[index(cell)] != 0;
}

bool Grid::isEndpoint(const Coord& cell) const {
    return cell == start_ || cell == target_;
}

void Grid::setWall(const Coord& cell, bool wall) {
    if (!inBounds(cell) || isEndpoint(cell)) {
        return;
    }
    walls_[index(cell)] = wall ? 1 : 0;
}

void Grid::toggleWall(const Coord& cell) {
    if (!inBounds(cell) || isEndpoint(cell)) {
        return;
    }
    walls_[index(cell)] = walls_[index(cell)] ? 0 : 1;
}

void Grid::clearWalls() {
    std::fill(walls_.begin(), walls_.end(), 0);
}

void Grid::clearBoard() {
    clearWalls();
    start_ = Coord(rows_ / 2, cols_ / 5);
    target_ = Coord(rows_ / 2, cols_ - cols_ / 5 - 1);
}

void Grid::randomWalls(unsigned int seed, int densityPercent) {
    clearWalls();
    std::srand(seed);
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            Coord cell(row, col);
            if (isEndpoint(cell)) {
                continue;
            }
            if ((std::rand() % 100) < densityPercent) {
                walls_[index(cell)] = 1;
            }
        }
    }
}

Coord Grid::start() const {
    return start_;
}

Coord Grid::target() const {
    return target_;
}

bool Grid::setStart(const Coord& cell) {
    if (!inBounds(cell) || cell == target_) {
        return false;
    }
    walls_[index(cell)] = 0;
    start_ = cell;
    return true;
}

bool Grid::setTarget(const Coord& cell) {
    if (!inBounds(cell) || cell == start_) {
        return false;
    }
    walls_[index(cell)] = 0;
    target_ = cell;
    return true;
}

int Grid::index(const Coord& cell) const {
    return cell.row * cols_ + cell.col;
}

Coord Grid::coordFromIndex(int indexValue) const {
    return Coord(indexValue / cols_, indexValue % cols_);
}

GridSnapshot Grid::snapshot() const {
    GridSnapshot snapshot;
    snapshot.rows = rows_;
    snapshot.cols = cols_;
    snapshot.start = start_;
    snapshot.target = target_;
    snapshot.walls = walls_;
    return snapshot;
}
