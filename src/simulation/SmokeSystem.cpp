#include "SmokeSystem.h"
#include <algorithm>
#include <cmath>

void SmokeSystem::spreadTick(Grid& grid, const Config& config) {
    // Dissipation: every cell's existing smoke decays a bit each tick.
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            Cell& cell = grid.at(r, c);
            if (cell.smoke() > 0.0) {
                cell.setSmoke(cell.smoke() * config.smokeDecayFactor);
                if (cell.smoke() < 0.05) {
                    cell.setSmoke(0.0);
                }
            }
        }
    }

    // Propagation: each Fire cell pushes smoke into nearby cells,
    // stronger the closer they are.
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.at(r, c).type() != CellType::Fire) {
                continue;
            }

            for (int dr = -config.smokeSpreadRadius; dr <= config.smokeSpreadRadius; ++dr) {
                for (int dc = -config.smokeSpreadRadius; dc <= config.smokeSpreadRadius; ++dc) {
                    int nr = r + dr;
                    int nc = c + dc;
                    if (!grid.isValid(nr, nc)) {
                        continue;
                    }
                    Cell& target = grid.at(nr, nc);
                    if (target.type() == CellType::Wall) {
                        continue; // walls block smoke entirely
                    }

                    int chebyshev = std::max(std::abs(dr), std::abs(dc));
                    if (chebyshev > config.smokeSpreadRadius) {
                        continue;
                    }

                    double contribution = config.smokeIntensityPerStep *
                                           (config.smokeSpreadRadius - chebyshev + 1);
                    double newSmoke = std::min(config.maxSmoke, target.smoke() + contribution);
                    target.setSmoke(newSmoke);
                }
            }
        }
    }
}
