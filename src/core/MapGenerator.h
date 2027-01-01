#pragma once

#include <vector>
#include <utility>
#include <random>
#include "Grid.h"
#include "Config.h"

/**
 * @file MapGenerator.h
 * @brief Procedurally populates a Grid with every amenity type at once
 * (walls, victims, recharge stations, water, exits, fire sources, smoke
 * detectors), enforcing a minimum spacing between them so they don't
 * cluster together, and verifying the result is fully connected
 * (regenerating if not) so every rescue mission is actually solvable.
 *
 * Deliberately Qt-free, like the rest of core/, so it can be unit
 * tested standalone (see tests/test_mapgen.cpp) and reused if the
 * rendering layer ever changes.
 *
 * Not part of the original SRS class diagram -- added in Phase 4 per
 * user request ("add all factors in one grid at once... far from each
 * other... different amenities each map"). See readPhase4.md.
 */
class MapGenerator {
public:
    struct Options {
        int wallClusterCount = 8;
        int wallClusterSize = 5;
        int victimCount = 4;
        int fireSourceCount = 2;
        int rechargeStationCount = 2;
        int waterCount = 2;
        int exitCount = 2;
        int smokeDetectorCount = 4;
        int minAmenityDistance = 4;      // Manhattan distance enforced between amenities (best-effort)
        int maxGenerationAttempts = 15;  // full regenerations tried before giving up on full connectivity
        unsigned int seed = 0;           // 0 => derive a random seed

        /// Scales amenity counts to grid size so a 10x10 grid isn't
        /// swamped and a 60x60 grid isn't nearly empty.
        static Options defaultsForGridSize(int rows, int cols);
    };

    struct Result {
        std::pair<int, int> robotStart;
        bool fullyConnected = false; // false means some amenities may be unreachable
    };

    Result generate(Grid& grid, const Options& options) const;

private:
    void placeWallClusters(Grid& grid, const Options& options, std::mt19937& rng) const;

    /// Places up to `count` cells of `type`, preferring candidates at
    /// least `minDistance` (Manhattan) from every point already in
    /// `placedPoints`. Falls back to progressively smaller distances
    /// (and finally "anywhere Empty") rather than failing outright, so
    /// generation always terminates. Successfully placed points are
    /// appended to `placedPoints`.
    void placeAmenities(Grid& grid, CellType type, int count, int minDistance,
                         std::vector<std::pair<int, int>>& placedPoints,
                         std::mt19937& rng) const;

    std::pair<int, int> pickRobotStart(const Grid& grid, std::mt19937& rng) const;

    bool isFullyConnected(const Grid& grid, std::pair<int, int> start) const;
};
