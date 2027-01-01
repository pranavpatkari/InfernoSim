#pragma once

#include "PathfindingAlgorithm.h"

/// Iterative deepening DFS: repeats depth-limited DFS with an
/// increasing depth cap until the goal is found. Recursive per SRS
/// section 13 pseudocode -- see readPhase2.md for the recursion-depth
/// caveat on very large grids.
class IDDFS : public PathfindingAlgorithm {
public:
    PathResult findPath(const Grid& grid,
                         std::pair<int, int> start,
                         std::pair<int, int> goal) override;
    const char* name() const override { return "IDDFS"; }

private:
    bool depthLimitedDFS(const Grid& grid,
                          std::pair<int, int> current,
                          std::pair<int, int> goal,
                          int depth,
                          int limit,
                          std::vector<std::vector<bool>>& visited,
                          std::vector<std::vector<std::pair<int, int>>>& cameFrom,
                          int& nodesExplored);
};
