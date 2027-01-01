#include "AStar.h"
#include "PathReconstruct.h"
#include <queue>
#include <limits>
#include <cmath>
#include <algorithm>

double AStar::heuristic(std::pair<int, int> a, std::pair<int, int> b) {
    return std::abs(a.first - b.first) + std::abs(a.second - b.second);
}

PathResult AStar::findPath(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal) {
    PathResult result;

    if (!grid.isValid(start.first, start.second) || !grid.isValid(goal.first, goal.second)) {
        return result;
    }

    const int rows = grid.rows();
    const int cols = grid.cols();
    const double INF = std::numeric_limits<double>::max();

    std::vector<std::vector<double>> gScore(rows, std::vector<double>(cols, INF));
    std::vector<std::vector<std::pair<int, int>>> cameFrom(
        rows, std::vector<std::pair<int, int>>(cols, {-1, -1}));
    std::vector<std::vector<bool>> closed(rows, std::vector<bool>(cols, false));

    using QueueEntry = std::pair<double, std::pair<int, int>>;
    auto cmp = [](const QueueEntry& a, const QueueEntry& b) { return a.first > b.first; };
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, decltype(cmp)> open(cmp);

    gScore[start.first][start.second] = 0.0;
    open.push({heuristic(start, goal), start});

    bool reachedGoal = false;

    while (!open.empty()) {
        auto [f, current] = open.top();
        open.pop();

        if (closed[current.first][current.second]) {
            continue;
        }
        closed[current.first][current.second] = true;
        result.nodesExplored++;

        if (current == goal) {
            reachedGoal = true;
            break;
        }

        for (const auto& neighbor : grid.neighbors(current.first, current.second)) {
            if (closed[neighbor.first][neighbor.second]) {
                continue;
            }
            double tentativeG = gScore[current.first][current.second] +
                                 grid.at(neighbor.first, neighbor.second).movementCost();
            if (tentativeG < gScore[neighbor.first][neighbor.second]) {
                gScore[neighbor.first][neighbor.second] = tentativeG;
                cameFrom[neighbor.first][neighbor.second] = current;
                double fScore = tentativeG + heuristic(neighbor, goal);
                open.push({fScore, neighbor});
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
