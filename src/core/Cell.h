#pragma once

#include "CellType.h"

/**
 * @file Cell.h
 * @brief Represents a single unit of the simulation Grid.
 *
 * A Cell is intentionally a plain data holder with light behaviour
 * (single responsibility: hold and expose per-cell state). It has no
 * knowledge of its neighbors or the Grid it lives in -- that
 * responsibility belongs to Grid.
 */
class Cell {
public:
    Cell();
    explicit Cell(CellType type);

    // --- Type -------------------------------------------------------
    CellType type() const { return m_type; }
    void setType(CellType type) { m_type = type; }

    // --- Fire / Smoke -------------------------------------------------
    double heat() const { return m_heat; }
    void setHeat(double heat) { m_heat = heat; }

    double smoke() const { return m_smoke; }
    void setSmoke(double smoke) { m_smoke = smoke; }

    int fireLevel() const { return m_fireLevel; }
    void setFireLevel(int level) { m_fireLevel = level; }

    // --- Pathfinding helpers -----------------------------------------
    double movementCost() const;
    bool visited() const { return m_visited; }
    void setVisited(bool visited) { m_visited = visited; }

    // --- Resources ------------------------------------------------
    double water() const { return m_water; }
    void setWater(double water) { m_water = water; }

    // --- Occupancy ------------------------------------------------
    bool victimPresent() const { return m_victimPresent; }
    void setVictimPresent(bool present) { m_victimPresent = present; }

    bool robotPresent() const { return m_robotPresent; }
    void setRobotPresent(bool present) { m_robotPresent = present; }

    // --- Smoke detector alert state (Phase 4) ------------------------
    bool alerted() const { return m_alerted; }
    void setAlerted(bool alerted) { m_alerted = alerted; }

    bool isWalkable() const;

    /// Resets the cell back to Empty with default state (keeps geometry-free).
    void reset();

private:
    CellType m_type;
    double m_heat;
    double m_smoke;
    int m_fireLevel;
    bool m_visited;
    double m_water;
    bool m_victimPresent;
    bool m_robotPresent;
    bool m_alerted;
};
