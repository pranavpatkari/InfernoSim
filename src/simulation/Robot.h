#pragma once

#include <vector>
#include <utility>
#include "../core/Config.h"

/**
 * @file Robot.h
 * @brief The rescue robot's mutable state: position, resources, and the
 * path it is currently following.
 *
 * Phase 1: Robot can be placed, given a straight-line-step move, and
 * tracks resource consumption. It does NOT yet do collision-aware
 * pathfinding -- Planner + Algorithms (Phase 2) will populate
 * m_currentPath intelligently. For now MainWindow drives it with simple
 * step calls so the end-to-end simulation loop (GUI -> tick -> render)
 * can be demonstrated and tested.
 */
class Robot {
public:
    explicit Robot(int startRow = 0, int startCol = 0, const Config& config = Config());

    int row() const { return m_row; }
    int col() const { return m_col; }

    double battery() const { return m_battery; }
    double water() const { return m_water; }
    double health() const { return m_health; }
    double speed() const { return m_speed; }
    int victimsSaved() const { return m_victimsSaved; }
    double distanceTravelled() const { return m_distanceTravelled; }
    bool isCarryingVictim() const { return m_carryingVictim; }

    const std::vector<std::pair<int, int>>& currentPath() const { return m_currentPath; }
    void setCurrentPath(const std::vector<std::pair<int, int>>& path) { m_currentPath = path; }

    std::pair<int, int> currentTarget() const { return m_currentTarget; }
    void setCurrentTarget(std::pair<int, int> target) { m_currentTarget = target; }

    /// Moves the robot one cell toward (row, col). Drains battery. Returns
    /// true if the robot actually moved.
    bool stepToward(int row, int col);

    /// Directly place the robot (used for reset / initial placement).
    void placeAt(int row, int col);

    /// Phase 4: two-stage rescue. Picking up does NOT count as saved yet
    /// -- only dropOffVictim() (at an Exit) increments victimsSaved.
    void pickUpVictim();
    void dropOffVictim();

    bool isBatteryDepleted() const { return m_battery <= 0.0; }
    bool isDestroyed() const { return m_health <= 0.0; }

    /// Phase 3: BatterySystem calls this while the robot is parked on a
    /// RechargeStation. Clamped at maxCapacity (== starting battery).
    void chargeBattery(double amount, double maxCapacity);

    /// Phase 3: WaterSystem calls this while the robot is parked on a
    /// Water cell. Clamped at maxCapacity (== starting water).
    void refillWater(double amount, double maxCapacity);

    /// Phase 3: WaterSystem calls this when extinguishing a Fire cell.
    void consumeWater(double amount);

    /// Phase 3: called when the robot stands in unextinguished fire.
    void takeDamage(double amount);

    void reset(int startRow, int startCol);

private:
    int m_row;
    int m_col;
    double m_battery;
    double m_water;
    double m_health;
    double m_speed;
    int m_victimsSaved;
    double m_distanceTravelled;
    bool m_carryingVictim;
    std::vector<std::pair<int, int>> m_currentPath;
    std::pair<int, int> m_currentTarget;
    Config m_config;
};
