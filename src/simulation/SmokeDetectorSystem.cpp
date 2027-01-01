#include "SmokeDetectorSystem.h"
#include <algorithm>
#include <cmath>

void SmokeDetectorSystem::updateTick(Grid& grid, const Config& config) const {
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            Cell& detectorCell = grid.at(r, c);
            if (detectorCell.type() != CellType::SmokeDetector) {
                continue;
            }

            bool detected = false;
            for (int dr = -config.smokeDetectorRadius; dr <= config.smokeDetectorRadius && !detected; ++dr) {
                for (int dc = -config.smokeDetectorRadius; dc <= config.smokeDetectorRadius && !detected; ++dc) {
                    int nr = r + dr;
                    int nc = c + dc;
                    if (!grid.isValid(nr, nc)) {
                        continue;
                    }
                    int chebyshev = std::max(std::abs(dr), std::abs(dc));
                    if (chebyshev > config.smokeDetectorRadius) {
                        continue;
                    }
                    const Cell& target = grid.at(nr, nc);
                    if (target.type() == CellType::Fire ||
                        target.smoke() >= config.smokeDetectorSmokeThreshold) {
                        detected = true;
                    }
                }
            }

            detectorCell.setAlerted(detected);
        }
    }
}
