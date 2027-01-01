#pragma once

#include <vector>
#include <utility>
#include "Cell.h"

/**
 * @file Grid.h
 * @brief 2D container of Cells. Owns cell storage and provides safe,
 * bounds-checked access plus neighbor queries used by pathfinding
 * algorithms.
 *
 * Deliberately Qt-free so it can be unit tested and reused by the
 * algorithms layer without a GUI dependency.
 */
class Grid {
public:
    Grid(int rows = 20, int cols = 20);

    int rows() const { return m_rows; }
    int cols() const { return m_cols; }

    bool isValid(int row, int col) const;

    Cell& at(int row, int col);
    const Cell& at(int row, int col) const;

    void resize(int rows, int cols);

    /// Resets every cell to Empty, keeping current dimensions.
    void clear();

    /// Returns the 4-directional (N/S/E/W) walkable neighbor coordinates.
    std::vector<std::pair<int, int>> neighbors(int row, int col) const;

    /// Marks every cell's `visited` flag false again (used between algorithm runs).
    void resetVisited();

private:
    int m_rows;
    int m_cols;
    std::vector<std::vector<Cell>> m_cells;
};
