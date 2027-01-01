#include "BatterySystem.h"

bool BatterySystem::isLow(const Robot& robot, const Config& config) const {
    return robot.battery() < config.startingBattery * config.batteryLowThresholdFraction;
}

void BatterySystem::rechargeTick(Robot& robot, const Config& config) const {
    robot.chargeBattery(config.batteryRechargePerTick, config.startingBattery);
}
