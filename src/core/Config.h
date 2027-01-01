#pragma once

/**
 * @file Config.h
 * @brief Centralized, tweakable simulation parameters.
 *
 * Phase 1 keeps this as a plain struct with sane defaults. Later phases
 * may extend this to load/save from JSON without changing call sites,
 * since all access goes through named fields rather than magic numbers
 * scattered through the codebase.
 */
struct Config {
    // Grid geometry
    int gridRows = 20;
    int gridCols = 20;
    int cellPixelSize = 28;

    // Simulation timing
    int tickIntervalMs = 300;

    // Fire system (used starting Phase 3)
    double fireSpreadProbability = 0.15;
    int maxFireLevel = 5;
    double fireIntensifyHeatStep = 8.0;
    double maxHeat = 100.0;
    double fireDamagePerFireLevel = 4.0; // robot health damage/tick if standing in unextinguished fire

    // Smoke system (used starting Phase 3)
    int smokeSpreadRadius = 2;
    double smokeDecayFactor = 0.85;       // existing smoke multiplied by this each tick (dissipation)
    double smokeIntensityPerStep = 3.0;   // smoke added per tick, scaled by proximity to fire
    double maxSmoke = 10.0;

    // Robot resource drain rates (used starting Phase 3)
    double batteryDrainPerMove = 1.0;
    double waterUsagePerExtinguish = 5.0;
    double startingBattery = 100.0;
    double startingWater = 50.0;

    // Battery system (Phase 3)
    double batteryLowThresholdFraction = 0.25; // below this fraction of startingBattery, robot seeks a RechargeStation
    double batteryRechargePerTick = 8.0;

    // Water system (Phase 3)
    double waterLowThresholdFraction = 0.2;    // below this fraction of startingWater, robot seeks a Water cell
    double waterRefillPerTick = 6.0;
    int extinguishFireLevelReduction = 3;      // fireLevel reduced by this much per extinguish tick

    // Smoke detector system (Phase 4)
    int smokeDetectorRadius = 3;               // Chebyshev radius a detector can sense
    double smokeDetectorSmokeThreshold = 2.0;  // smoke() value that counts as "detected"
};
