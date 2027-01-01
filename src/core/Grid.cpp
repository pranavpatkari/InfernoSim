#include "Grid.h"
#include <stdexcept>

Grid::Grid(int rows, int cols) : m_rows(rows), m_cols(cols) {
    m_cells.assign(m_rows, std::vector<Cell>(m_cols));
}

bool Grid::isValid(int row, int col) const {
    return row >= 0 && row < m_rows && col >= 0 && col < m_cols;
}

Cell& Grid::at(int row, int col) {
    if (!isValid(row, col)) {
        throw std::out_of_range("Grid::at - coordinates out of range");
    }
    return m_cells[row][col];
}

const Cell& Grid::at(int row, int col) const {
    if (!isValid(row, col)) {
        throw std::out_of_range("Grid::at - coordinates out of range");
    }
    return m_cells[row][col];
}

void Grid::resize(int rows, int cols) {
    m_rows = rows;
    m_cols = cols;
    m_cells.assign(m_rows, std::vector<Cell>(m_cols));
}

void Grid::clear() {
    for (auto& row : m_cells) {
        for (auto& cell : row) {
            cell.reset();
        }
    }
}

std::vector<std::pair<int, int>> Grid::neighbors(int row, int col) const {
    std::vector<std::pair<int, int>> result;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        int nr = row + dr[i];
        int nc = col + dc[i];
        if (isValid(nr, nc) && m_cells[nr][nc].isWalkable()) {
            result.emplace_back(nr, nc);
        }
    }
    return result;
}

void Grid::resetVisited() {
    for (auto& row : m_cells) {
        for (auto& cell : row) {
            cell.setVisited(false);
        }
    }
}
