#pragma once

#include "PathfindingAlgorithm.h"

/// Dijkstra: uniform-cost search using Cell::movementCost() as edge
/// weight, no heuristic. Guaranteed optimal like A-Star but explores
/// more nodes -- useful as the Analysis Window's baseline comparison
/// against A-Star (SRS section 19, "Algorithm Ranking").
class Dijkstra : public PathfindingAlgorithm {
public:
    PathResult findPath(const Grid& grid,
                         std::pair<int, int> start,
                         std::pair<int, int> goal) override;
    const char* name() const override { return "Dijkstra"; }
};
