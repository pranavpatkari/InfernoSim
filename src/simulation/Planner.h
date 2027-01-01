#pragma once

#include <memory>
#include <utility>
#include "../algorithms/AlgorithmType.h"
#include "../algorithms/PathfindingAlgorithm.h"
#include "../algorithms/PathResult.h"
#include "../core/Grid.h"

/**
 * @file Planner.h
 * @brief Owns a single `PathfindingAlgorithm` instance (Strategy
 * pattern) and rebuilds it whenever the selected AlgorithmType changes.
 *
 * This is the missing link identified in readPhase1.md deviation #2:
 * Simulation asks Planner for a path; Planner doesn't know or care about
 * Robot, Grid ticking, or GUI concerns -- just "given a grid, start, and
 * goal, find a path with whichever algorithm is currently selected."
 */
class Planner {
public:
    Planner();

    void setAlgorithm(AlgorithmType type);
    AlgorithmType algorithm() const { return m_type; }

    PathResult plan(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal);

private:
    void rebuildAlgorithm();

    AlgorithmType m_type;
    std::unique_ptr<PathfindingAlgorithm> m_algorithm;
};
