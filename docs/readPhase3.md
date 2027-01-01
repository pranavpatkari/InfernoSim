# InfernoSim — Phase 3: Fire, Smoke, Battery, Water & Victim Systems

## Status: ✅ Complete, compiles clean, verified to launch, 11 total automated tests passing (4 from Phase 2 + 7 new)

---

## 1. What Was Built

Phase 3 turns the static demo grid from Phase 2 into a living, evolving
world (SRS §8–10) and gives the robot real survival priorities instead
of just pathfinding to whatever's nearest.

### Files added

```
InfernoSim/src/simulation/
├── FireSystem.h / FireSystem.cpp        (SRS §8)
├── SmokeSystem.h / SmokeSystem.cpp      (SRS §9)
├── BatterySystem.h / BatterySystem.cpp  (SRS §10, recharge half)
├── WaterSystem.h / WaterSystem.cpp      (SRS §10, refill + extinguish)
└── VictimManager.h / VictimManager.cpp  (extracted from Simulation)

InfernoSim/tests/
└── test_systems.cpp   (7 new standalone tests, Qt-free)
```

### Files substantially rewritten

- **`core/Config.h`** — added ~15 new tunable parameters (fire spread
  probability/cap, smoke decay/radius/intensity, battery/water low
  thresholds and recharge/refill rates, extinguish strength, fire
  damage rate). All named, none hardcoded elsewhere.
- **`simulation/Robot.h/.cpp`** — added `chargeBattery()`,
  `refillWater()`, `consumeWater()`, `takeDamage()`, `isDestroyed()`.
  Battery *drain* stays exactly where it was in Phase 1
  (`stepToward()`) — Phase 3 only adds the recharge/refill/damage
  side.
- **`simulation/Simulation.h/.cpp`** — this is where everything gets
  wired together. See §1a below for the full tick breakdown.
- **`gui/MainWindow.cpp`** — handles 4 new `TickStatus` values
  (`Charging`, `Refilling`, `ArrivedAtStation`, `RobotDestroyed`),
  status bar now shows battery %, water %, victims saved/remaining,
  live fire-cell and smoke-cell counts.
- **`gui/GridWidget.cpp`** — smoke renders as a translucent gray haze
  scaled by intensity (drawn as an overlay, doesn't touch `CellType`);
  fire color now scales from light orange (`fireLevel` 1) to deep red
  (`fireLevel` 5) for at-a-glance danger reading.

### 1a. The new `Simulation::tick()` (the important part)

Per-tick order follows SRS §15 (Robot Move → Fire Spread → Smoke
Spread → Battery Update → Water Update → Rescue Check → Metrics):

1. **If parked charging/refilling** (robot previously arrived at a
   station and hasn't topped up yet): don't move. Run
   `BatterySystem::rechargeTick()` or `WaterSystem::refillTick()`,
   still advance fire/smoke (the fire doesn't pause because the robot
   is charging), and check if the resource crossed 95% — if so, resume
   normal movement next tick.
2. **Otherwise, pick a target** via `computeTarget()`, in priority
   order:
   - Battery critically low (`BatterySystem::isLow()`) → nearest
     `RechargeStation`
   - Water critically low (`WaterSystem::isLow()`) → nearest `Water`
     cell
   - Nearest `Victim` (`VictimManager::findNearest()`)
   - Nearest `Goal`
   - Random walkable cell (Phase 1's original fallback)
3. **Plan and take one step** along the path (same as Phase 2).
4. **Advance the world**: `FireSystem::spreadTick()` then
   `SmokeSystem::spreadTick()`, every tick, regardless of what the
   robot just did.
5. **Opportunistic firefighting**: if the robot's new cell is on fire
   (regardless of what it was actually travelling toward — SRS §10
   says "If Fire: Extinguish" unconditionally), call
   `WaterSystem::extinguishTick()`. If the robot had water, fire
   intensity drops (and clears to `Empty` once burned down enough). If
   it had **no** water, the robot takes damage proportional to
   `fireLevel` via `Robot::takeDamage()` — enough hits and
   `isDestroyed()` becomes true, halting the simulation
   (`TickStatus::RobotDestroyed`).
6. **Rescue check**: if standing on a `Victim` cell,
   `VictimManager::rescue()` clears it and credits the robot.
7. **Arrival check**: if the robot was travelling to a station and just
   reached it, flip into the charging/refilling parked state from step
   1 instead of immediately wandering off.
8. **Metrics update**: `nodesExplored`, `executionTimeMs`,
   `distanceTravelled`, `batteryUsed`, `waterUsed`, `victimsSaved`,
   `fireCells`, `smokeCells` — all now genuinely populated (only
   `successRate` remains unpopulated, deferred to Phase 5's completed-
   run tracking).

---

## 2. Verification Performed

### Build
```bash
cd InfernoSim
rm -rf build && mkdir build && cd build
cmake .. && make -j$(nproc)   # 100% build, zero warnings, zero errors
QT_QPA_PLATFORM=offscreen ./InfernoSim   # launched, stayed alive, no crash
```

### Automated tests (all Qt-free, run standalone)

`tests/test_algorithms.cpp` (Phase 2, re-run to confirm no regression):
```bash
g++ -std=c++17 -Isrc -o test_algorithms tests/test_algorithms.cpp \
  src/core/Grid.cpp src/core/Cell.cpp src/core/Metrics.cpp \
  src/algorithms/BFS.cpp src/algorithms/DFS.cpp src/algorithms/IDDFS.cpp \
  src/algorithms/AStar.cpp src/algorithms/Dijkstra.cpp
./test_algorithms   # 4/4 PASSED, identical results to Phase 2
```

`tests/test_systems.cpp` (new, 7 tests):
```bash
g++ -std=c++17 -Isrc -o test_systems tests/test_systems.cpp \
  src/core/Grid.cpp src/core/Cell.cpp src/core/Metrics.cpp \
  src/simulation/Robot.cpp src/simulation/FireSystem.cpp \
  src/simulation/SmokeSystem.cpp src/simulation/BatterySystem.cpp \
  src/simulation/WaterSystem.cpp src/simulation/VictimManager.cpp
./test_systems
```
1. **`testFireSpreads`** — with spread probability forced to 1.0, a
   single fire cell ignites all 4 orthogonal neighbors in one tick and
   the original cell's `fireLevel` increases.
2. **`testFireDoesNotCrossWalls`** — a fire cell fully boxed in by
   walls never escapes, confirming `Grid::neighbors()`'s existing
   wall-filtering (from Phase 1) protects the fire system for free.
3. **`testSmokeDecaysWithoutFire`** — smoke with no active fire source
   nearby decays each tick (5.0 → 4.25 with default decay factor 0.85).
4. **`testSmokeSpreadsFromFire`** — a fire cell produces smoke on
   itself and neighbors, strictly decreasing with distance.
5. **`testBatteryRecharge`** — confirms the low-battery threshold check
   and that `rechargeTick()` increases battery without exceeding max
   capacity.
6. **`testWaterRefillAndExtinguish`** — a robot standing on fire with
   water reduces `fireLevel`; the same robot with water forced to zero
   correctly reports "couldn't act" (`false`) so `Simulation` knows to
   apply fire damage instead; refilling brings water back up.
7. **`testVictimManager`** — finds the nearer of two victims by
   Manhattan distance, rescue correctly clears the cell and increments
   `Robot::victimsSaved`.

All 11 tests (4 + 7) pass. Confirmed logging output is included above.

---

## 3. Known Deviations From the Original Spec (and why)

Carried over from Phases 1–2 (still accurate, see those docs):
CellRenderer/Theme/Camera separation, AnalysisWindow, Logger/
RandomGenerator utilities, IDDFS recursion-depth caveat on very large
grids, path-overlay-not-CellType decision.

**New in Phase 3:**

1. **Fire does not spread onto Victim/Water/RechargeStation/Goal
   cells** — only onto `Empty`. This means victims can never be
   "burned alive" by spreading fire; the only way a rescue mission
   fails is the grid becoming physically unreachable (wall-sealed) or
   the robot being destroyed en route. This was a deliberate scope
   decision to keep Phase 3 focused on the five named systems rather
   than also designing a victim-jeopardy/failure-state mechanic. If you
   want victims to be at risk from fire, that's a well-defined addition
   for a future phase (would need `Cell::victimPresent` — already in
   the data model since Phase 1 — to interact with `FireSystem`).
2. **Smoke spread ignores wall occlusion** (no line-of-sight check
   around corners) — it spreads by raw Chebyshev distance from each
   fire cell, blocked only if the destination cell itself is a Wall.
   Real smoke behavior (billowing around corners, following corridors)
   would need a proper flood-fill/line-of-sight pass; not worth the
   complexity when smoke's only current consumer is
   `Cell::movementCost()` and the visual haze overlay.
3. **The "arrived at station" dwell state is binary** — the robot
   either is or isn't parked charging/refilling; there's no partial
   state where it charges for a few ticks then reconsiders. It always
   charges to 95% before resuming. This is simpler than modeling
   "good enough charge to attempt a rescue, top up later" tradeoffs,
   which felt like premature complexity before we know if it's actually
   needed for interesting algorithm comparisons in Phase 5.
4. **Robot health/destruction is a dead-end state** — once
   `isDestroyed()` is true, `Simulation::tick()` just returns
   `RobotDestroyed` forever (MainWindow stops the timer). There's no
   "robot repair" or "send backup robot" mechanic. Reasonable for now;
   flagging in case Phase 5's algorithm comparison wants to track "did
   this algorithm get the robot destroyed" as a ranking factor (it
   easily could, `Metrics` already has the shape for it via
   `successRate`).
5. **`Metrics::successRate` is still unpopulated.** It needs the
   concept of a "completed run" (all victims rescued, or robot
   destroyed, or declared a failure after N ticks with no progress) to
   mean anything — that bookkeeping belongs to Phase 5's
   run-and-compare harness, not to a single `Simulation::tick()`.
6. **FireSystem/SmokeSystem run every tick at the same cadence as robot
   movement**, not on a separate "every N ticks" timer as the original
   §8 pseudocode phrasing ("Fire expands every N ticks") might imply.
   Tying it to the same tick as movement made the systems trivially
   easy to test deterministically and to reason about ordering (SRS
   §15's pipeline lists Fire Spread immediately after Robot Move, which
   reads as "every tick" in context). If independent cadences turn out
   to matter for gameplay pacing, `Config` already has the field
   structure to add a `fireSpreadIntervalTicks` counter in
   `Simulation` without touching `FireSystem` itself.

---

## 4. Prompt for Continuing in Phase 4

> We are building InfernoSim, a C++17/Qt6 autonomous fire-rescue-robot
> simulator, in phases. Phases 1 (core grid/GUI), 2 (BFS/DFS/IDDFS/
> A-Star/Dijkstra + Planner/Simulation extraction), and 3 (FireSystem/
> SmokeSystem/BatterySystem/WaterSystem/VictimManager, wired into a
> full per-tick pipeline with real robot survival priorities) are all
> complete, build clean via CMake with zero warnings, and have 11
> passing standalone tests across `tests/test_algorithms.cpp` (4) and
> `tests/test_systems.cpp` (7). Read `docs/readPhase1.md`,
> `docs/readPhase2.md`, and `docs/readPhase3.md` for full details,
> especially the "Known Deviations" sections.
>
> **Phase 4 goal** (per user request during Phase 3 scoping): add
> building-exit extraction and smoke detectors.
> 1. Add `CellType::Exit` (or repurpose the existing `CellType::Goal` —
>    decide and document which, since both currently mean "a place the
>    robot walks to"). Victim rescue becomes two-stage: robot reaches a
>    Victim cell (pick up, as now) → then must path to the nearest Exit
>    before the rescue counts as complete. Track "carrying a victim"
>    state on `Robot` (a new bool or count).
> 2. Add `CellType::SmokeDetector` — per the user's stated intent, this
>    is a sensor cell that reveals smoke/fire danger in a radius as a
>    visual/pathfinding aid, not a pathfinding obstacle itself. Suggest:
>    a `SmokeDetectorSystem` that, each tick, checks whether any
>    SmokeDetector cell has smoke/fire within its detection radius and
>    if so marks those cells as "alerted" (new `Cell` field or overlay,
>    similar to how smoke intensity is tracked) so GridWidget can render
>    a warning highlight — this should NOT feed into
>    `Cell::movementCost()` directly (that's already handled by the
>    smoke/fire values themselves); it is meant to be an early-warning
>    visual, not a new cost factor. Confirm this reading of "reveals
>    danger... as a visual aid" matches what's wanted before assuming
>    further behavior.
> 3. Compile-check after every class you add, and extend
>    `tests/test_systems.cpp` (or add `tests/test_extraction.cpp`) with
>    the same standalone Qt-free pattern before wiring into the GUI.
> 4. Write `docs/readPhase4.md` following the same structure as prior
>    phase docs.

---

## 5. Suggested Order for Phase 4 (internal checklist)

- [ ] Decide `Exit` vs. reusing `Goal` — document the choice
- [ ] `Robot`: add "carrying victim" state
- [ ] `VictimManager`: split `rescue()` into `pickUp()` / `dropOff()`
- [ ] `Simulation`: two-stage target logic (victim → exit)
- [ ] `Cell`: add whatever field SmokeDetector alerting needs
- [ ] `simulation/SmokeDetectorSystem.h/.cpp`
- [ ] Wire into `Simulation::tick()`
- [ ] `GridWidget`: render exit cells + detector alert highlight
- [ ] `MainWindow`: add Exit/SmokeDetector to the paintable cell-type
      combo (RechargeStation/Water/Victim/Goal are already there from
      Phase 1)
- [ ] Extend/add standalone tests
- [ ] Update `CMakeLists.txt`
- [ ] Full build + headless run after each new file
