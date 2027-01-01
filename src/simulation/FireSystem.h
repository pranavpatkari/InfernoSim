#pragma once

#include <random>
#include "../core/Grid.h"
#include "../core/Config.h"

/**
 * @file FireSystem.h
 * @brief Per-tick fire spread and intensification (SRS section 8).
 *
 * Deliberately Qt-free, like every other core/simulation class, so it
 * can be unit tested standalone (see tests/test_systems.cpp).
 *
 * Known simplification (documented in readPhase3.md): fire spreads onto
 * Empty cells only. Victim/Water/RechargeStation/Goal/Wall cells act as
 * natural fire breaks. Real fire would threaten victims directly; that
 * jeopardy mechanic is deferred so Phase 3 stays focused on the five
 * systems it was scoped for.
 */
class FireSystem {
public:
    /// Advances fire by one tick: existing Fire cells intensify (heat/
    /// fireLevel increase, capped), and each has a chance to ignite
    /// adjacent Empty cells. Newly ignited cells this tick do not
    /// themselves spread again until the next tick (snapshot-then-apply).
    void spreadTick(Grid& grid, const Config& config, std::mt19937& rng);
};
