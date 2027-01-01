#include "MapGenerator.h"
#include <algorithm>
#include <cmath>
#include <queue>

MapGenerator::Options MapGenerator::Options::defaultsForGridSize(int rows, int cols) {
    Options options;
    int area = rows * cols;

    // Roughly scale counts to area, with sane floors so tiny grids
    // still get at least one of everything important.
    options.wallClusterCount = std::max(3, area / 50);
    options.wallClusterSize = std::max(3, std::min(rows, cols) / 3);
    options.victimCount = std::max(2, area / 90);
    options.fireSourceCount = std::max(1, area / 150);
    options.rechargeStationCount = std::max(1, area / 180);
    options.waterCount = std::max(1, area / 180);
    options.exitCount = std::max(1, area / 250);
    options.smokeDetectorCount = std::max(2, area / 100);
    options.minAmenityDistance = std::max(2, std::min(rows, cols) / 5);
    return options;
}

void MapGenerator::placeWallClusters(Grid& grid, const Options& options, std::mt19937& rng) const {
    std::uniform_int_distribution<int> rowDist(0, grid.rows() - 1);
    std::uniform_int_distribution<int> colDist(0, grid.cols() - 1);
    std::uniform_int_distribution<int> dirDist(0, 3);
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int cluster = 0; cluster < options.wallClusterCount; ++cluster) {
        int r = rowDist(rng);
        int c = colDist(rng);

        for (int step = 0; step < options.wallClusterSize; ++step) {
            if (!grid.isValid(r, c)) {
                break;
            }
            if (grid.at(r, c).type() == CellType::Empty) {
                grid.at(r, c).setType(CellType::Wall);
            }

            auto candidates = grid.neighbors(r, c); // already excludes non-walkable (Wall) cells
            if (candidates.empty()) {
                break;
            }
            auto next = candidates[dirDist(rng) % candidates.size()];
            r = next.first;
            c = next.second;
        }
    }
}

void MapGenerator::placeAmenities(Grid& grid, CellType type, int count, int minDistance,
                                   std::vector<std::pair<int, int>>& placedPoints,
                                   std::mt19937& rng) const {
    std::uniform_int_distribution<int> rowDist(0, grid.rows() - 1);
    std::uniform_int_distribution<int> colDist(0, grid.cols() - 1);

    for (int i = 0; i < count; ++i) {
        bool placed = false;

        // Try progressively relaxed distance requirements so generation
        // always terminates instead of looping forever on a crowded grid.
        for (int requiredDistance = minDistance; requiredDistance >= 0 && !placed; --requiredDistance) {
            const int attemptsPerDistance = 200;
            for (int attempt = 0; attempt < attemptsPerDistance; ++attempt) {
                int r = rowDist(rng);
                int c = colDist(rng);
                if (grid.at(r, c).type() != CellType::Empty) {
                    continue;
                }

                bool farEnough = true;
                for (const auto& p : placedPoints) {
                    int dist = std::abs(r - p.first) + std::abs(c - p.second);
                    if (dist < requiredDistance) {
                        farEnough = false;
                        break;
                    }
                }

                if (farEnough) {
                    grid.at(r, c).setType(type);
                    placedPoints.emplace_back(r, c);
                    placed = true;
                    break;
                }
            }
        }
        // If still not placed after exhausting all distances down to 0,
        // there simply wasn't an Empty cell left -- accept fewer than
        // requested rather than looping forever (documented in
        // readPhase4.md as a known limitation on very crowded grids).
    }
}

std::pair<int, int> MapGenerator::pickRobotStart(const Grid& grid, std::mt19937& rng) const {
    std::uniform_int_distribution<int> rowDist(0, grid.rows() - 1);
    std::uniform_int_distribution<int> colDist(0, grid.cols() - 1);

    for (int attempt = 0; attempt < 500; ++attempt) {
        int r = rowDist(rng);
        int c = colDist(rng);
        if (grid.at(r, c).type() == CellType::Empty) {
            return {r, c};
        }
    }
    // Grid fully occupied -- extremely unlikely with sane options, but
    // fall back to (0,0) rather than crashing.
    return {0, 0};
}

bool MapGenerator::isFullyConnected(const Grid& grid, std::pair<int, int> start) const {
    std::vector<std::vector<bool>> visited(grid.rows(), std::vector<bool>(grid.cols(), false));
    std::queue<std::pair<int, int>> frontier;
    frontier.push(start);
    visited[start.first][start.second] = true;

    while (!frontier.empty()) {
        auto current = frontier.front();
        frontier.pop();
        for (const auto& neighbor : grid.neighbors(current.first, current.second)) {
            if (!visited[neighbor.first][neighbor.second]) {
                visited[neighbor.first][neighbor.second] = true;
                frontier.push(neighbor);
            }
        }
    }

    // Every Victim/RechargeStation/Water/Exit cell must be reachable --
    // fire sources and smoke detectors are not required to be (fire
    // shouldn't need to be "reachable" and a detector is a fixed sensor,
    // not a robot destination).
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            CellType type = grid.at(r, c).type();
            bool mustReach = (type == CellType::Victim || type == CellType::RechargeStation ||
                               type == CellType::Water || type == CellType::Goal);
            if (mustReach && !visited[r][c]) {
                return false;
            }
        }
    }
    return true;
}

MapGenerator::Result MapGenerator::generate(Grid& grid, const Options& options) const {
    std::random_device rd;
    unsigned int seed = (options.seed != 0) ? options.seed : rd();
    std::mt19937 rng(seed);

    Result result;

    for (int attempt = 0; attempt < options.maxGenerationAttempts; ++attempt) {
        grid.clear();
        placeWallClusters(grid, options, rng);

        std::pair<int, int> start = pickRobotStart(grid, rng);
        std::vector<std::pair<int, int>> placedPoints = {start};

        // Exits and survival stations first (highest priority for
        // guaranteed spacing from the robot's start and each other),
        // then victims, then the more decorative/sensory amenities.
        placeAmenities(grid, CellType::Goal, options.exitCount, options.minAmenityDistance, placedPoints, rng);
        placeAmenities(grid, CellType::RechargeStation, options.rechargeStationCount,
                        options.minAmenityDistance, placedPoints, rng);
        placeAmenities(grid, CellType::Water, options.waterCount, options.minAmenityDistance,
                        placedPoints, rng);
        placeAmenities(grid, CellType::Victim, options.victimCount, options.minAmenityDistance,
                        placedPoints, rng);
        placeAmenities(grid, CellType::SmokeDetector, options.smokeDetectorCount,
                        options.minAmenityDistance, placedPoints, rng);
        placeAmenities(grid, CellType::Fire, options.fireSourceCount, options.minAmenityDistance,
                        placedPoints, rng);

        if (isFullyConnected(grid, start)) {
            result.robotStart = start;
            result.fullyConnected = true;
            return result;
        }

        result.robotStart = start; // keep the most recent attempt in case all attempts fail
    }

    result.fullyConnected = false;
    return result;
}
