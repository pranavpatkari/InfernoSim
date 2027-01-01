#pragma once

#include "PathfindingAlgorithm.h"

/// Depth-first search (iterative, stack-based to avoid recursion-depth
/// issues on large grids). Does NOT guarantee a shortest path -- it
/// exists for algorithmic comparison against BFS/A* in the Analysis
/// Window (Phase 5), per SRS section 12.
class DFS : public PathfindingAlgorithm {
public:
    PathResult findPath(const Grid& grid,
                         std::pair<int, int> start,
                         std::pair<int, int> goal) override;
    const char* name() const override { return "DFS"; }
};
