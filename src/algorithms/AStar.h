#pragma once

#include "PathfindingAlgorithm.h"

/// A-Star: cost-aware best-first search using Manhattan-distance
/// heuristic + Cell::movementCost() as edge weight, so it naturally
/// routes around fire/smoke rather than just walls (per SRS section 14).
class AStar : public PathfindingAlgorithm {
public:
    PathResult findPath(const Grid& grid,
                         std::pair<int, int> start,
                         std::pair<int, int> goal) override;
    const char* name() const override { return "A-Star"; }

private:
    static double heuristic(std::pair<int, int> a, std::pair<int, int> b);
};
