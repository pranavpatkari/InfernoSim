#pragma once

#include "../core/Grid.h"
#include "../core/Config.h"

/**
 * @file SmokeSystem.h
 * @brief Per-tick smoke dissipation + propagation from Fire cells
 * (SRS section 9).
 *
 * Smoke is tracked as `Cell::smoke()` (a continuous intensity, already
 * factored into `Cell::movementCost()` since Phase 1), independent of
 * `CellType` -- a cell can be Empty/Victim/Water/etc *and* carry smoke.
 * `CellType::Smoke` remains available as a manually-painted terrain
 * type from the toolbar but is not set automatically by this system.
 *
 * Known simplification (documented in readPhase3.md): smoke spreads by
 * straight-line Chebyshev distance and does not respect wall occlusion
 * (no line-of-sight check around corners). Good enough for gameplay/
 * pathfinding-cost purposes in Phase 3.
 */
class SmokeSystem {
public:
    /// Decays existing smoke everywhere (dissipation), then adds smoke
    /// near each Fire cell proportional to proximity, capped at
    /// config.maxSmoke.
    void spreadTick(Grid& grid, const Config& config);
};
