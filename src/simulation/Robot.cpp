#include "Robot.h"
#include <cmath>
#include <algorithm>

Robot::Robot(int startRow, int startCol, const Config& config)
    : m_row(startRow),
      m_col(startCol),
      m_battery(config.startingBattery),
      m_water(config.startingWater),
      m_health(100.0),
      m_speed(1.0),
      m_victimsSaved(0),
      m_distanceTravelled(0.0),
      m_carryingVictim(false),
      m_currentTarget(startRow, startCol),
      m_config(config) {}

bool Robot::stepToward(int targetRow, int targetCol) {
    if (isBatteryDepleted()) {
        return false;
    }
    if (m_row == targetRow && m_col == targetCol) {
        return false;
    }

    int dr = (targetRow > m_row) ? 1 : (targetRow < m_row ? -1 : 0);
    int dc = (targetCol > m_col) ? 1 : (targetCol < m_col ? -1 : 0);

    // Simple 4-directional step: prioritize row movement, then column,
    // so the robot never moves diagonally (keeps grid semantics clean).
    if (dr != 0) {
        m_row += dr;
    } else if (dc != 0) {
        m_col += dc;
    }

    m_distanceTravelled += 1.0;
    m_battery = std::max(0.0, m_battery - m_config.batteryDrainPerMove);
    return true;
}

void Robot::placeAt(int row, int col) {
    m_row = row;
    m_col = col;
}

void Robot::chargeBattery(double amount, double maxCapacity) {
    m_battery = std::min(maxCapacity, m_battery + amount);
}

void Robot::refillWater(double amount, double maxCapacity) {
    m_water = std::min(maxCapacity, m_water + amount);
}

void Robot::consumeWater(double amount) {
    m_water = std::max(0.0, m_water - amount);
}

void Robot::takeDamage(double amount) {
    m_health = std::max(0.0, m_health - amount);
}

void Robot::pickUpVictim() {
    m_carryingVictim = true;
}

void Robot::dropOffVictim() {
    if (m_carryingVictim) {
        m_victimsSaved += 1;
        m_carryingVictim = false;
    }
}

void Robot::reset(int startRow, int startCol) {
    m_row = startRow;
    m_col = startCol;
    m_battery = m_config.startingBattery;
    m_water = m_config.startingWater;
    m_health = 100.0;
    m_victimsSaved = 0;
    m_distanceTravelled = 0.0;
    m_carryingVictim = false;
    m_currentPath.clear();
    m_currentTarget = {startRow, startCol};
}
