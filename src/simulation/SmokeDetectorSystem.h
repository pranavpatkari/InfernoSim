#pragma once

#include "../core/Grid.h"
#include "../core/Config.h"

/**
 * @file SmokeDetectorSystem.h
 * @brief Per-tick check for CellType::SmokeDetector cells: does this
 * sensor detect fire or heavy smoke within its radius? If so, mark it
 * `alerted` for GridWidget to render as a visual warning.
 *
 * Deliberately does NOT feed into Cell::movementCost() -- that's
 * already handled directly by each cell's own fire/smoke values (since
 * Phase 1/3). A smoke detector is an early-warning visual aid, not a
 * new pathfinding cost factor, per the scoping decision made when this
 * class was requested.
 */
class SmokeDetectorSystem {
public:
    void updateTick(Grid& grid, const Config& config) const;
};
