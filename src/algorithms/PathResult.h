#pragma once

#include <vector>
#include <utility>

/**
 * @file PathResult.h
 * @brief Common return type for every PathfindingAlgorithm.
 *
 * `path` includes both the start and goal cells (empty if `found` is
 * false). `nodesExplored` feeds directly into Metrics for the future
 * AnalysisWindow (Phase 5) algorithm-comparison charts.
 */
struct PathResult {
    std::vector<std::pair<int, int>> path;
    int nodesExplored = 0;
    bool found = false;
};
