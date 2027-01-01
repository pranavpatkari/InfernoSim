#include "WaterSystem.h"
#include <algorithm>

bool WaterSystem::isLow(const Robot& robot, const Config& config) const {
    return robot.water() < config.startingWater * config.waterLowThresholdFraction;
}

void WaterSystem::refillTick(Robot& robot, const Config& config) const {
    robot.refillWater(config.waterRefillPerTick, config.startingWater);
}

bool WaterSystem::extinguishTick(Robot& robot, Grid& grid, const Config& config) const {
    Cell& cell = grid.at(robot.row(), robot.col());
    if (cell.type() != CellType::Fire) {
        return true; // nothing to extinguish, not a failure
    }
    if (robot.water() <= 0.0) {
        return false; // no water -- caller should apply fire damage
    }

    double used = std::min(robot.water(), config.waterUsagePerExtinguish);
    robot.consumeWater(used);

    int newLevel = cell.fireLevel() - config.extinguishFireLevelReduction;
    if (newLevel <= 0) {
        cell.setType(CellType::Empty);
        cell.setFireLevel(0);
        cell.setHeat(0.0);
    } else {
        cell.setFireLevel(newLevel);
    }
    return true;
}
