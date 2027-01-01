#include "Simulation.h"
#include <chrono>
#include <cmath>
#include <climits>

Simulation::Simulation(Grid* grid, Robot* robot, Metrics* metrics, const Config& config)
    : m_grid(grid),
      m_robot(robot),
      m_metrics(metrics),
      m_config(config),
      m_pathIndex(0),
      m_target(robot->row(), robot->col()),
      m_hasTarget(false),
      m_targetKind(TargetKind::None),
      m_stationedCharging(false),
      m_stationedRefilling(false),
      m_rng(std::random_device{}()) {}

bool Simulation::findNearestCellOfType(CellType type, std::pair<int, int> from,
                                        std::pair<int, int>& outPos) const {
    bool found = false;
    int bestDist = INT_MAX;

    for (int r = 0; r < m_grid->rows(); ++r) {
        for (int c = 0; c < m_grid->cols(); ++c) {
            if (m_grid->at(r, c).type() == type) {
                int dist = std::abs(r - from.first) + std::abs(c - from.second);
                if (dist < bestDist) {
                    bestDist = dist;
                    outPos = {r, c};
                    found = true;
                }
            }
        }
    }
    return found;
}

std::pair<int, int> Simulation::computeTarget() {
    std::pair<int, int> pos = {m_robot->row(), m_robot->col()};
    std::pair<int, int> found;

    // Priority 1: survival -- battery critically low overrides everything.
    if (m_batterySystem.isLow(*m_robot, m_config) &&
        findNearestCellOfType(CellType::RechargeStation, pos, found)) {
        m_hasTarget = true;
        m_targetKind = TargetKind::RechargeStation;
        return found;
    }

    // Priority 2: water critically low.
    if (m_waterSystem.isLow(*m_robot, m_config) &&
        findNearestCellOfType(CellType::Water, pos, found)) {
        m_hasTarget = true;
        m_targetKind = TargetKind::WaterStation;
        return found;
    }

    // Priority 3: if already carrying a rescued victim, head straight
    // for the nearest Exit rather than looking for another victim.
    if (m_robot->isCarryingVictim() &&
        findNearestCellOfType(CellType::Goal, pos, found)) {
        m_hasTarget = true;
        m_targetKind = TargetKind::Goal;
        return found;
    }

    // Priority 4: mission -- nearest victim.
    if (m_victimManager.findNearest(*m_grid, pos, found)) {
        m_hasTarget = true;
        m_targetKind = TargetKind::Victim;
        return found;
    }

    // Priority 5: nearest exit (fallback wander target once no victims remain).
    if (findNearestCellOfType(CellType::Goal, pos, found)) {
        m_hasTarget = true;
        m_targetKind = TargetKind::Goal;
        return found;
    }

    // Fallback: random walkable cell (Phase 1's original demo behaviour,
    // preserved for grids with no victims/goals placed yet).
    std::uniform_int_distribution<int> rowDist(0, m_grid->rows() - 1);
    std::uniform_int_distribution<int> colDist(0, m_grid->cols() - 1);
    for (int attempt = 0; attempt < 50; ++attempt) {
        int r = rowDist(m_rng);
        int c = colDist(m_rng);
        if (m_grid->at(r, c).isWalkable()) {
            m_hasTarget = true;
            m_targetKind = TargetKind::Random;
            return {r, c};
        }
    }

    m_hasTarget = false;
    m_targetKind = TargetKind::None;
    return pos;
}

void Simulation::planPathIfNeeded() {
    bool needsNewPath = m_path.empty() || m_pathIndex >= m_path.size();
    if (!needsNewPath) {
        return;
    }

    std::pair<int, int> start = {m_robot->row(), m_robot->col()};
    m_target = computeTarget();

    if (m_target == start) {
        m_path.clear();
        m_pathIndex = 0;
        return;
    }

    auto clockStart = std::chrono::steady_clock::now();
    PathResult result = m_planner.plan(*m_grid, start, m_target);
    auto clockEnd = std::chrono::steady_clock::now();

    m_metrics->nodesExplored = result.nodesExplored;
    m_metrics->executionTimeMs =
        std::chrono::duration<double, std::milli>(clockEnd - clockStart).count();

    if (result.found && result.path.size() > 1) {
        m_path = result.path;
        m_pathIndex = 1; // index 0 is the robot's current cell
    } else {
        m_path.clear();
        m_pathIndex = 0;
    }
}

void Simulation::advanceWorld() {
    m_fireSystem.spreadTick(*m_grid, m_config, m_rng);
    m_smokeSystem.spreadTick(*m_grid, m_config);
    m_smokeDetectorSystem.updateTick(*m_grid, m_config);

    int fireCount = 0, smokeCount = 0;
    for (int r = 0; r < m_grid->rows(); ++r) {
        for (int c = 0; c < m_grid->cols(); ++c) {
            const Cell& cell = m_grid->at(r, c);
            if (cell.type() == CellType::Fire) ++fireCount;
            if (cell.smoke() > 0.5) ++smokeCount;
        }
    }
    m_metrics->fireCells = fireCount;
    m_metrics->smokeCells = smokeCount;
}

TickStatus Simulation::tick() {
    if (m_robot->isBatteryDepleted()) {
        return TickStatus::BatteryDepleted;
    }

    // If parked charging/refilling, don't move -- just top up and let
    // the world keep evolving around the robot.
    if (m_stationedCharging) {
        m_batterySystem.rechargeTick(*m_robot, m_config);
        advanceWorld();
        m_metrics->batteryUsed = m_config.startingBattery - m_robot->battery();
        if (m_robot->battery() >= m_config.startingBattery * 0.95) {
            m_stationedCharging = false;
            m_path.clear();
            m_pathIndex = 0;
        }
        return TickStatus::Charging;
    }
    if (m_stationedRefilling) {
        m_waterSystem.refillTick(*m_robot, m_config);
        advanceWorld();
        m_metrics->waterUsed = m_config.startingWater - m_robot->water();
        if (m_robot->water() >= m_config.startingWater * 0.95) {
            m_stationedRefilling = false;
            m_path.clear();
            m_pathIndex = 0;
        }
        return TickStatus::Refilling;
    }

    planPathIfNeeded();

    if (m_path.empty() || m_pathIndex >= m_path.size()) {
        advanceWorld(); // world keeps evolving even if the robot is stuck
        return TickStatus::NoPathFound;
    }

    auto next = m_path[m_pathIndex];
    m_robot->stepToward(next.first, next.second);
    ++m_pathIndex;

    // SRS section 15 order: Robot Move -> Fire Spread -> Smoke Spread ->
    // Battery Update -> Water Update -> Rescue Check -> Metrics.
    advanceWorld();

    m_metrics->distanceTravelled = m_robot->distanceTravelled();
    m_metrics->batteryUsed = m_config.startingBattery - m_robot->battery();
    m_metrics->waterUsed = m_config.startingWater - m_robot->water();

    Cell& cell = m_grid->at(m_robot->row(), m_robot->col());

    // Opportunistic firefighting: SRS section 10 says "If Fire:
    // Extinguish" unconditionally, regardless of what the robot was
    // actually travelling toward.
    if (cell.type() == CellType::Fire) {
        bool hadWater = m_waterSystem.extinguishTick(*m_robot, *m_grid, m_config);
        m_metrics->waterUsed = m_config.startingWater - m_robot->water();
        if (!hadWater) {
            m_robot->takeDamage(cell.fireLevel() * m_config.fireDamagePerFireLevel);
            if (m_robot->isDestroyed()) {
                return TickStatus::RobotDestroyed;
            }
        }
    }

    if (cell.type() == CellType::Victim) {
        m_victimManager.pickUp(*m_grid, *m_robot, {m_robot->row(), m_robot->col()});
        m_path.clear();
        m_pathIndex = 0;
        return TickStatus::VictimPickedUp;
    }

    if (cell.type() == CellType::Goal && m_robot->isCarryingVictim()) {
        m_victimManager.dropOff(*m_robot);
        m_metrics->victimsSaved = m_robot->victimsSaved();
        m_path.clear();
        m_pathIndex = 0;
        return TickStatus::VictimRescued;
    }

    if (m_targetKind == TargetKind::RechargeStation && cell.type() == CellType::RechargeStation) {
        m_stationedCharging = true;
        return TickStatus::ArrivedAtStation;
    }
    if (m_targetKind == TargetKind::WaterStation && cell.type() == CellType::Water) {
        m_stationedRefilling = true;
        return TickStatus::ArrivedAtStation;
    }

    if (m_robot->isBatteryDepleted()) {
        return TickStatus::BatteryDepleted;
    }

    return TickStatus::Moved;
}

void Simulation::reset(int startRow, int startCol) {
    m_robot->reset(startRow, startCol);
    m_path.clear();
    m_pathIndex = 0;
    m_hasTarget = false;
    m_targetKind = TargetKind::None;
    m_target = {startRow, startCol};
    m_stationedCharging = false;
    m_stationedRefilling = false;
    m_metrics->reset();
}

int Simulation::victimsRemaining() const {
    return m_victimManager.countRemaining(*m_grid);
}
