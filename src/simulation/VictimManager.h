#pragma once

#include <utility>
#include "../core/Grid.h"
#include "Robot.h"

/**
 * @file VictimManager.h
 * @brief Owns victim lookup + rescue, extracted out of Simulation so
 * that class doesn't re-accumulate the kind of mixed responsibilities
 * MainWindow had before the Phase 2 refactor (see readPhase2.md
 * deviation #2 for that precedent).
 *
 * Phase 4: rescue is now two-stage (SRS-consistent with "carry victim
 * out of the building"): pickUp() clears the victim cell and marks the
 * robot as carrying; dropOff() -- called once the robot reaches an
 * Exit cell -- actually credits the rescue.
 */
class VictimManager {
public:
    bool findNearest(const Grid& grid, std::pair<int, int> from, std::pair<int, int>& outPos) const;

    /// Clears the victim at `pos` to Empty and marks `robot` as
    /// carrying. Caller must have already confirmed the cell holds a
    /// victim. Does NOT increment victimsSaved -- see dropOff().
    void pickUp(Grid& grid, Robot& robot, std::pair<int, int> pos) const;

    /// Call when the robot reaches an Exit cell while carrying a
    /// victim. Increments Robot::victimsSaved and clears carrying state.
    /// No-op if the robot isn't currently carrying anyone.
    void dropOff(Robot& robot) const;

    /// Counts victims not yet picked up (does not include victims
    /// currently being carried but not yet dropped off).
    int countRemaining(const Grid& grid) const;
};
