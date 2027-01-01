#include "VictimManager.h"
#include <climits>
#include <cmath>

bool VictimManager::findNearest(const Grid& grid, std::pair<int, int> from,
                                 std::pair<int, int>& outPos) const {
    bool found = false;
    int bestDist = INT_MAX;

    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.at(r, c).type() == CellType::Victim) {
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

void VictimManager::pickUp(Grid& grid, Robot& robot, std::pair<int, int> pos) const {
    Cell& cell = grid.at(pos.first, pos.second);
    cell.setType(CellType::Empty);
    cell.setVictimPresent(false);
    robot.pickUpVictim();
}

void VictimManager::dropOff(Robot& robot) const {
    robot.dropOffVictim();
}

int VictimManager::countRemaining(const Grid& grid) const {
    int count = 0;
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.at(r, c).type() == CellType::Victim) {
                ++count;
            }
        }
    }
    return count;
}
