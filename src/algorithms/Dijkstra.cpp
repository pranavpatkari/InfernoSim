#include "Dijkstra.h"
#include "PathReconstruct.h"
#include <queue>
#include <limits>
#include <algorithm>

PathResult Dijkstra::findPath(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal) {
    PathResult result;

    if (!grid.isValid(start.first, start.second) || !grid.isValid(goal.first, goal.second)) {
        return result;
    }

    const int rows = grid.rows();
    const int cols = grid.cols();
    const double INF = std::numeric_limits<double>::max();

    std::vector<std::vector<double>> dist(rows, std::vector<double>(cols, INF));
    std::vector<std::vector<std::pair<int, int>>> cameFrom(
        rows, std::vector<std::pair<int, int>>(cols, {-1, -1}));
    std::vector<std::vector<bool>> closed(rows, std::vector<bool>(cols, false));

    using QueueEntry = std::pair<double, std::pair<int, int>>;
    auto cmp = [](const QueueEntry& a, const QueueEntry& b) { return a.first > b.first; };
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, decltype(cmp)> open(cmp);

    dist[start.first][start.second] = 0.0;
    open.push({0.0, start});

    bool reachedGoal = false;

    while (!open.empty()) {
        auto [d, current] = open.top();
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
            double tentative = dist[current.first][current.second] +
                                grid.at(neighbor.first, neighbor.second).movementCost();
            if (tentative < dist[neighbor.first][neighbor.second]) {
                dist[neighbor.first][neighbor.second] = tentative;
                cameFrom[neighbor.first][neighbor.second] = current;
                open.push({tentative, neighbor});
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
