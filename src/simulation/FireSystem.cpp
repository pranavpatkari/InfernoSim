#include "FireSystem.h"
#include <vector>
#include <utility>
#include <algorithm>

void FireSystem::spreadTick(Grid& grid, const Config& config, std::mt19937& rng) {
    std::uniform_real_distribution<double> chance(0.0, 1.0);

    // Snapshot current fire cells first so intensification/spread this
    // tick is based on the state at the *start* of the tick, not cells
    // ignited moments earlier in the same pass.
    std::vector<std::pair<int, int>> fireCells;
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.at(r, c).type() == CellType::Fire) {
                fireCells.emplace_back(r, c);
            }
        }
    }

    std::vector<std::pair<int, int>> toIgnite;

    for (const auto& pos : fireCells) {
        Cell& fireCell = grid.at(pos.first, pos.second);

        // Existing fire intensifies over time, capped.
        fireCell.setFireLevel(std::min(fireCell.fireLevel() + 1, config.maxFireLevel));
        fireCell.setHeat(std::min(fireCell.heat() + config.fireIntensifyHeatStep, config.maxHeat));

        for (const auto& neighbor : grid.neighbors(pos.first, pos.second)) {
            Cell& neighborCell = grid.at(neighbor.first, neighbor.second);
            if (neighborCell.type() == CellType::Empty) {
                if (chance(rng) < config.fireSpreadProbability) {
                    toIgnite.push_back(neighbor);
                }
            }
        }
    }

    for (const auto& pos : toIgnite) {
        Cell& cell = grid.at(pos.first, pos.second);
        if (cell.type() == CellType::Empty) {
            cell.setType(CellType::Fire);
            cell.setFireLevel(1);
            cell.setHeat(config.fireIntensifyHeatStep);
        }
    }
}
