#include "DFS.h"
#include "PathReconstruct.h"
#include <stack>
#include <algorithm>

PathResult DFS::findPath(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal) {
    PathResult result;

    if (!grid.isValid(start.first, start.second) || !grid.isValid(goal.first, goal.second)) {
        return result;
    }

    const int rows = grid.rows();
    const int cols = grid.cols();

    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
    std::vector<std::vector<std::pair<int, int>>> cameFrom(
        rows, std::vector<std::pair<int, int>>(cols, {-1, -1}));

    std::stack<std::pair<int, int>> frontier;
    frontier.push(start);
    visited[start.first][start.second] = true;

    bool reachedGoal = (start == goal);

    while (!frontier.empty() && !reachedGoal) {
        auto current = frontier.top();
        frontier.pop();
        result.nodesExplored++;

        if (current == goal) {
            reachedGoal = true;
            break;
        }

        for (const auto& neighbor : grid.neighbors(current.first, current.second)) {
            if (!visited[neighbor.first][neighbor.second]) {
                visited[neighbor.first][neighbor.second] = true;
                cameFrom[neighbor.first][neighbor.second] = current;
                frontier.push(neighbor);
            }
        }
    }

    if (!reachedGoal) {
        return result;
    }

    result.path = reconstructPath(cameFrom, start, goal);
    result.found = !result.path.empty();
    return result;
}
