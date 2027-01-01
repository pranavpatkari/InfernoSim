#pragma once

#include <string>

/**
 * @file Metrics.h
 * @brief Aggregated statistics for one simulation run, later consumed by
 * the AnalysisWindow (Phase 5) for cross-algorithm comparison charts.
 */
class Metrics {
public:
    Metrics();

    void reset();

    /// Produces a compact human-readable summary (used in the status bar for now).
    std::string toString() const;

    int nodesExplored = 0;
    double executionTimeMs = 0.0;
    long memoryBytes = 0;
    double distanceTravelled = 0.0;
    double batteryUsed = 0.0;
    double waterUsed = 0.0;
    int victimsSaved = 0;
    int fireCells = 0;
    int smokeCells = 0;
    double successRate = 0.0;
};
