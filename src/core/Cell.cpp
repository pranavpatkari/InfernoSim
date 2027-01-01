#include "Cell.h"

Cell::Cell()
    : m_type(CellType::Empty),
      m_heat(0.0),
      m_smoke(0.0),
      m_fireLevel(0),
      m_visited(false),
      m_water(0.0),
      m_victimPresent(false),
      m_robotPresent(false),
      m_alerted(false) {}

Cell::Cell(CellType type) : Cell() {
    m_type = type;
}

double Cell::movementCost() const {
    // Base cost is 1.0; fire, smoke, and heat make traversal more expensive
    // (or impossible), which downstream algorithms (A*, Dijkstra) use as
    // edge weights.
    if (m_type == CellType::Wall) {
        return -1.0; // sentinel: not traversable
    }
    double cost = 1.0;
    cost += m_fireLevel * 2.0;
    cost += m_smoke * 0.5;
    return cost;
}

bool Cell::isWalkable() const {
    return m_type != CellType::Wall;
}

void Cell::reset() {
    m_type = CellType::Empty;
    m_heat = 0.0;
    m_smoke = 0.0;
    m_fireLevel = 0;
    m_visited = false;
    m_water = 0.0;
    m_victimPresent = false;
    m_robotPresent = false;
    m_alerted = false;
}
