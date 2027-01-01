#pragma once

#include <utility>
#include "PathResult.h"
#include "../core/Grid.h"

/**
 * @file PathfindingAlgorithm.h
 * @brief Strategy-pattern interface for BFS, DFS, IDDFS, A-Star, and Dijkstra.
 *
 * Kept Qt-free like the rest of core/algorithms. Every implementation
 * uses its own local visited/came-from bookkeeping rather than mutating
 * Cell state, so running an algorithm has no side effects on the Grid
 * itself (only Simulation mutates cells, e.g. clearing a rescued
 * victim).
 */
class PathfindingAlgorithm {
public:
    virtual ~PathfindingAlgorithm() = default;

    virtual PathResult findPath(const Grid& grid,
                                 std::pair<int, int> start,
                                 std::pair<int, int> goal) = 0;

    virtual const char* name() const = 0;
};
