#pragma once

#include <vector>
#include <utility>
#include <algorithm>

/**
 * @file PathReconstruct.h
 * @brief Small shared helper so BFS, DFS, IDDFS, A-Star, and Dijkstra don't each
 * duplicate the "walk cameFrom back to start" logic.
 */
inline std::vector<std::pair<int, int>> reconstructPath(
    const std::vector<std::vector<std::pair<int, int>>>& cameFrom,
    std::pair<int, int> start,
    std::pair<int, int> goal) {
    std::vector<std::pair<int, int>> path;
    std::pair<int, int> current = goal;

    while (current != start) {
        path.push_back(current);
        std::pair<int, int> prev = cameFrom[current.first][current.second];
        if (prev.first == -1 && prev.second == -1) {
            // Broken chain -- should not happen if the caller only calls
            // this after confirming the goal was reached.
            return {};
        }
        current = prev;
    }
    path.push_back(start);

    std::reverse(path.begin(), path.end());
    return path;
}
