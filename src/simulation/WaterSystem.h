#pragma once

#include "../core/Config.h"
#include "../core/Grid.h"
#include "Robot.h"

/**
 * @file WaterSystem.h
 * @brief Water-refill and fire-extinguishing logic (SRS section 10,
 * "If Water Empty: Refill" / "If Fire: Extinguish").
 */
class WaterSystem {
public:
    bool isLow(const Robot& robot, const Config& config) const;
    void refillTick(Robot& robot, const Config& config) const;

    /// Attempts to extinguish fire at the robot's current cell.
    /// Returns true if the robot had water to act (even if the fire
    /// isn't fully out yet), false if it has no water at all -- the
    /// caller (Simulation) uses `false` to apply fire damage instead.
    bool extinguishTick(Robot& robot, Grid& grid, const Config& config) const;
};
