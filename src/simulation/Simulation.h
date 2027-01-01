#pragma once

#include <vector>
#include <utility>
#include <random>
#include "../core/Grid.h"
#include "../core/Config.h"
#include "../core/Metrics.h"
#include "Robot.h"
#include "Planner.h"
#include "FireSystem.h"
#include "SmokeSystem.h"
#include "BatterySystem.h"
#include "WaterSystem.h"
#include "VictimManager.h"
#include "SmokeDetectorSystem.h"
#include "../algorithms/AlgorithmType.h"

/// Outcome of a single Simulation::tick(), so MainWindow can show an
/// appropriate status message without knowing simulation internals.
enum class TickStatus {
    Moved,
    VictimPickedUp,
    VictimRescued,
    Charging,
    Refilling,
    ArrivedAtStation,
    NoPathFound,
    BatteryDepleted,
    RobotDestroyed,
    Idle
};

/// What kind of cell the robot is currently travelling toward, so
/// Simulation knows what to do on arrival (rescue vs. start charging
/// vs. start refilling vs. nothing).
enum class TargetKind {
    None,
    Victim,
    Goal,
    RechargeStation,
    WaterStation,
    Random
};

/**
 * @file Simulation.h
 * @brief Owns the per-tick simulation logic. Phase 3 adds real resource
 * management on top of Phase 2's pathfinding: the robot now prioritizes
 * survival (recharge/refill when low) over its rescue mission, the
 * world itself evolves every tick (fire spreads, smoke drifts/decays),
 * and standing in unextinguished fire actually hurts the robot.
 *
 * Per-tick order follows SRS section 15: Robot Move -> Fire Spread ->
 * Smoke Spread -> Battery Update -> Water Update -> Rescue Check ->
 * Metrics. (Battery/Water "update" here means the opportunistic
 * extinguish-or-take-damage check, plus charging/refilling when
 * parked at a station.)
 *
 * Target priority: RechargeStation (if battery low) > Water (if water
 * low) > Exit (if carrying a victim) > nearest Victim > nearest Exit
 * (fallback wander target if no victims exist) > random walkable cell.
 */
class Simulation {
public:
    Simulation(Grid* grid, Robot* robot, Metrics* metrics, const Config& config);

    void setAlgorithm(AlgorithmType type) { m_planner.setAlgorithm(type); }
    AlgorithmType algorithm() const { return m_planner.algorithm(); }

    TickStatus tick();

    /// Resets robot position/resources, clears any in-flight path, and
    /// exits any charging/refilling state.
    void reset(int startRow, int startCol);

    std::pair<int, int> currentTarget() const { return m_target; }
    const std::vector<std::pair<int, int>>& currentPath() const { return m_path; }
    bool hasTarget() const { return m_hasTarget; }
    TargetKind targetKind() const { return m_targetKind; }
    int victimsRemaining() const;

private:
    std::pair<int, int> computeTarget();
    bool findNearestCellOfType(CellType type, std::pair<int, int> from,
                                std::pair<int, int>& outPos) const;
    void planPathIfNeeded();
    void advanceWorld(); // fire + smoke spread, run every tick regardless of robot state

    Grid* m_grid;
    Robot* m_robot;
    Metrics* m_metrics;
    Config m_config;

    Planner m_planner;
    FireSystem m_fireSystem;
    SmokeSystem m_smokeSystem;
    BatterySystem m_batterySystem;
    WaterSystem m_waterSystem;
    VictimManager m_victimManager;
    SmokeDetectorSystem m_smokeDetectorSystem;

    std::vector<std::pair<int, int>> m_path;
    size_t m_pathIndex;
    std::pair<int, int> m_target;
    bool m_hasTarget;
    TargetKind m_targetKind;

    bool m_stationedCharging;
    bool m_stationedRefilling;

    std::mt19937 m_rng;
};
