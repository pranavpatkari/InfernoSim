#include "IDDFS.h"
#include "PathReconstruct.h"
#include <algorithm>

bool IDDFS::depthLimitedDFS(const Grid& grid,
                             std::pair<int, int> current,
                             std::pair<int, int> goal,
                             int depth,
                             int limit,
                             std::vector<std::vector<bool>>& visited,
                             std::vector<std::vector<std::pair<int, int>>>& cameFrom,
                             int& nodesExplored) {
    nodesExplored++;

    if (current == goal) {
        return true;
    }
    if (depth >= limit) {
        return false;
    }

    for (const auto& neighbor : grid.neighbors(current.first, current.second)) {
        if (!visited[neighbor.first][neighbor.second]) {
            visited[neighbor.first][neighbor.second] = true;
            cameFrom[neighbor.first][neighbor.second] = current;
            if (depthLimitedDFS(grid, neighbor, goal, depth + 1, limit, visited, cameFrom, nodesExplored)) {
                return true;
            }
        }
    }

    return false;
}

PathResult IDDFS::findPath(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal) {
    PathResult result;

    if (!grid.isValid(start.first, start.second) || !grid.isValid(goal.first, goal.second)) {
        return result;
    }

    const int rows = grid.rows();
    const int cols = grid.cols();
    const int maxDepth = rows * cols;

    for (int limit = 0; limit <= maxDepth; ++limit) {
        std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
        std::vector<std::vector<std::pair<int, int>>> cameFrom(
            rows, std::vector<std::pair<int, int>>(cols, {-1, -1}));

        visited[start.first][start.second] = true;
        int nodesExplored = 0;

        if (depthLimitedDFS(grid, start, goal, 0, limit, visited, cameFrom, nodesExplored)) {
            result.nodesExplored = nodesExplored;
            result.path = reconstructPath(cameFrom, start, goal);
            result.found = !result.path.empty();
            return result;
        }

        result.nodesExplored += nodesExplored;
    }

    return result;
}
