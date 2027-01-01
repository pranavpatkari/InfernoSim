#pragma once

#include "../core/Config.h"
#include "Robot.h"

/**
 * @file BatterySystem.h
 * @brief Recharge-station logic (SRS section 10, "If Battery Low:
 * Recharge"). Battery *drain* stays in Robot::stepToward (unchanged
 * since Phase 1) -- this class only owns the recharge side and the
 * low-battery threshold check that Simulation uses to decide when to
 * redirect the robot toward a RechargeStation.
 */
class BatterySystem {
public:
    bool isLow(const Robot& robot, const Config& config) const;
    void rechargeTick(Robot& robot, const Config& config) const;
};
