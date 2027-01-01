#pragma once

/**
 * @file CellType.h
 * @brief Enumerates every terrain / entity classification a Cell can hold.
 *
 * This is a pure, dependency-free enum (no Qt, no STL containers) so that
 * it can be included from core, simulation, algorithms, and gui layers
 * without pulling in unwanted dependencies.
 */
enum class CellType {
    Empty,
    Wall,
    Fire,
    Smoke,
    Victim,
    Water,
    RechargeStation,
    Robot,
    Goal,           // Phase 4: repurposed as the building Exit victims must be carried to
    Path,
    SmokeDetector   // Phase 4: sensor cell, alerts when fire/smoke is nearby (see SmokeDetectorSystem)
};

/**
 * @brief Returns a short human-readable name for a CellType.
 * Useful for debugging, status bars, and tooltips.
 */
inline const char* cellTypeToString(CellType type) {
    switch (type) {
        case CellType::Empty:           return "Empty";
        case CellType::Wall:            return "Wall";
        case CellType::Fire:            return "Fire";
        case CellType::Smoke:           return "Smoke";
        case CellType::Victim:          return "Victim";
        case CellType::Water:           return "Water";
        case CellType::RechargeStation: return "RechargeStation";
        case CellType::Robot:           return "Robot";
        case CellType::Goal:            return "Exit";
        case CellType::Path:            return "Path";
        case CellType::SmokeDetector:   return "SmokeDetector";
    }
    return "Unknown";
}
