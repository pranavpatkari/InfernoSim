#include <iostream>
#include <cassert>
#include <random>
#include "core/Grid.h"
#include "core/Config.h"
#include "simulation/Robot.h"
#include "simulation/FireSystem.h"
#include "simulation/SmokeSystem.h"
#include "simulation/BatterySystem.h"
#include "simulation/WaterSystem.h"
#include "simulation/VictimManager.h"
#include "simulation/SmokeDetectorSystem.h"

void testFireSpreads() {
    Config config;
    config.fireSpreadProbability = 1.0; // deterministic: always spreads
    Grid grid(5, 5);
    grid.at(2, 2).setType(CellType::Fire);
    grid.at(2, 2).setFireLevel(1);

    std::mt19937 rng(42);
    FireSystem fireSystem;

    int countBefore = 0;
    for (int r = 0; r < grid.rows(); ++r)
        for (int c = 0; c < grid.cols(); ++c)
            if (grid.at(r, c).type() == CellType::Fire) ++countBefore;
    assert(countBefore == 1);

    fireSystem.spreadTick(grid, config, rng);

    int countAfter = 0;
    for (int r = 0; r < grid.rows(); ++r)
        for (int c = 0; c < grid.cols(); ++c)
            if (grid.at(r, c).type() == CellType::Fire) ++countAfter;

    // With probability 1.0, all 4 orthogonal neighbors of (2,2) should ignite.
    assert(countAfter == 5 && "Fire should spread to all 4 neighbors with probability 1.0");
    assert(grid.at(2, 2).fireLevel() == 2 && "Original fire cell should intensify");

    std::cout << "testFireSpreads: PASSED (fire count " << countBefore << " -> " << countAfter << ")\n";
}

void testFireDoesNotCrossWalls() {
    Config config;
    config.fireSpreadProbability = 1.0;
    Grid grid(3, 3);
    grid.at(1, 1).setType(CellType::Fire);
    grid.at(1, 0).setType(CellType::Wall);
    grid.at(0, 1).setType(CellType::Wall);
    grid.at(2, 1).setType(CellType::Wall);
    grid.at(1, 2).setType(CellType::Wall);

    std::mt19937 rng(1);
    FireSystem fireSystem;
    fireSystem.spreadTick(grid, config, rng);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (r == 1 && c == 1) continue;
            assert(grid.at(r, c).type() != CellType::Fire && "Fire must not spread through/onto walls");
        }
    }
    std::cout << "testFireDoesNotCrossWalls: PASSED\n";
}

void testSmokeDecaysWithoutFire() {
    Config config;
    Grid grid(3, 3);
    grid.at(1, 1).setSmoke(5.0);

    SmokeSystem smokeSystem;
    smokeSystem.spreadTick(grid, config); // no fire cells -> only decay applies

    assert(grid.at(1, 1).smoke() < 5.0 && "Smoke should decay when no fire is feeding it");
    std::cout << "testSmokeDecaysWithoutFire: PASSED (5.0 -> " << grid.at(1, 1).smoke() << ")\n";
}

void testSmokeSpreadsFromFire() {
    Config config;
    Grid grid(5, 5);
    grid.at(2, 2).setType(CellType::Fire);

    SmokeSystem smokeSystem;
    smokeSystem.spreadTick(grid, config);

    assert(grid.at(2, 2).smoke() > 0.0 && "Fire cell itself should carry smoke");
    assert(grid.at(2, 1).smoke() > 0.0 && "Adjacent cell should receive smoke");
    assert(grid.at(2, 1).smoke() > grid.at(2, 0).smoke() && "Smoke should be stronger closer to the fire");
    std::cout << "testSmokeSpreadsFromFire: PASSED\n";
}

void testBatteryRecharge() {
    Config config;
    BatterySystem batterySystem;

    Robot fresh(0, 0, config);
    assert(!batterySystem.isLow(fresh, config) && "Full battery should not be considered low");

    // Simulate drain by moving repeatedly in place-ish (stepToward requires different target;
    // just call chargeBattery negative isn't available, so drain via many stepToward calls
    // toward an alternating target to force movement each call).
    Robot draining(0, 0, config);
    for (int i = 0; i < 80; ++i) {
        draining.stepToward((i % 2 == 0) ? 1 : 0, 0);
    }
    assert(batterySystem.isLow(draining, config) && "Battery should be low after many moves");

    double beforeCharge = draining.battery();
    batterySystem.rechargeTick(draining, config);
    assert(draining.battery() > beforeCharge && "Recharge tick should increase battery");
    assert(draining.battery() <= config.startingBattery && "Battery must not exceed max capacity");

    std::cout << "testBatteryRecharge: PASSED\n";
}

void testWaterRefillAndExtinguish() {
    Config config;
    Grid grid(3, 3);
    grid.at(1, 1).setType(CellType::Fire);
    grid.at(1, 1).setFireLevel(2);

    Robot robot(1, 1, config); // robot standing directly on the fire cell
    WaterSystem waterSystem;

    assert(robot.water() > 0.0);
    bool hadWater = waterSystem.extinguishTick(robot, grid, config);
    assert(hadWater && "Robot with water should be able to act on fire");
    assert(grid.at(1, 1).fireLevel() < 2 && "Fire level should drop after extinguishing");

    // Drain water to zero, then confirm extinguish reports no-water.
    robot.consumeWater(1000.0);
    assert(robot.water() == 0.0);
    grid.at(1, 1).setType(CellType::Fire);
    grid.at(1, 1).setFireLevel(3);
    bool hadWaterNow = waterSystem.extinguishTick(robot, grid, config);
    assert(!hadWaterNow && "Robot with no water should report failure to extinguish");

    // Refill.
    assert(waterSystem.isLow(robot, config));
    waterSystem.refillTick(robot, config);
    assert(robot.water() > 0.0 && "Refill tick should add water");

    std::cout << "testWaterRefillAndExtinguish: PASSED\n";
}

void testVictimManager() {
    Grid grid(5, 5);
    grid.at(3, 3).setType(CellType::Victim);
    grid.at(0, 0).setType(CellType::Victim);

    VictimManager victimManager;
    assert(victimManager.countRemaining(grid) == 2);

    std::pair<int, int> nearest;
    bool found = victimManager.findNearest(grid, {1, 1}, nearest);
    assert(found);
    assert(nearest == std::make_pair(0, 0) && "Should find the closer victim by Manhattan distance");

    Config config;
    Robot robot(0, 0, config);
    victimManager.pickUp(grid, robot, {0, 0});
    assert(grid.at(0, 0).type() == CellType::Empty && "Rescued victim cell should clear to Empty");
    assert(robot.isCarryingVictim() && "Robot should be carrying the victim after pickUp");
    assert(robot.victimsSaved() == 0 && "victimsSaved should not increment until dropOff");
    victimManager.dropOff(robot);
    assert(!robot.isCarryingVictim() && "Robot should no longer be carrying after dropOff");
    assert(robot.victimsSaved() == 1 && "victimsSaved should increment on dropOff");
    assert(victimManager.countRemaining(grid) == 1);

    std::cout << "testVictimManager: PASSED\n";
}

void testSmokeDetectorAlertsOnNearbyFire() {
    Config config;
    Grid grid(7, 7);
    grid.at(3, 3).setType(CellType::SmokeDetector);
    grid.at(3, 5).setType(CellType::Fire); // within default radius 3

    SmokeDetectorSystem detectorSystem;
    detectorSystem.updateTick(grid, config);

    assert(grid.at(3, 3).alerted() && "Detector should alert when fire is within its radius");

    // Move fire far away -- detector should clear on next tick.
    grid.at(3, 5).setType(CellType::Empty);
    detectorSystem.updateTick(grid, config);
    assert(!grid.at(3, 3).alerted() && "Detector should clear alert once danger leaves its radius");

    std::cout << "testSmokeDetectorAlertsOnNearbyFire: PASSED\n";
}

int main() {
    testFireSpreads();
    testFireDoesNotCrossWalls();
    testSmokeDecaysWithoutFire();
    testSmokeSpreadsFromFire();
    testBatteryRecharge();
    testWaterRefillAndExtinguish();
    testVictimManager();
    testSmokeDetectorAlertsOnNearbyFire();
    std::cout << "\nALL PHASE 3 SYSTEM TESTS PASSED\n";
    return 0;
}
