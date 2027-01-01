#pragma once

#include "PathfindingAlgorithm.h"

/// Unweighted breadth-first search. Guarantees shortest path in terms of
/// number of steps (ignores fire/smoke movement cost).
class BFS : public PathfindingAlgorithm {
public:
    PathResult findPath(const Grid& grid,
                         std::pair<int, int> start,
                         std::pair<int, int> goal) override;
    const char* name() const override { return "BFS"; }
};
