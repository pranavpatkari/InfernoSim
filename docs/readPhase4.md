# InfernoSim — Phase 4: Procedural Maps, Two-Stage Rescue & Smoke Detectors

## Status: ✅ Complete, compiles clean, verified to launch, 15 total automated tests passing (4 + 8 + 3 across three test files)

---

## 1. What Was Built

Phase 4 answers three things you asked for directly: (1) all amenities
placed in one grid at once, (2) spaced apart from each other rather than
clustered, and (3) a different layout every time you generate a new map.
It also finishes the two roadmap items `readPhase3.md` flagged for this
phase (building-exit extraction, smoke detectors) and adds the
scaffolding Phase 5 will need (rerunning the *same* map with a different
algorithm).

### Files added

```
InfernoSim/src/core/
└── MapGenerator.h / MapGenerator.cpp

InfernoSim/src/simulation/
└── SmokeDetectorSystem.h / SmokeDetectorSystem.cpp

InfernoSim/tests/
└── test_mapgen.cpp   (3 new standalone tests, Qt-free)
```

### Files substantially modified

- **`core/CellType.h`** — added `SmokeDetector`. `Goal` is now
  documented as meaning "the building Exit" rather than a generic
  waypoint (see deviation #1).
- **`core/Cell.h/.cpp`** — added `alerted` flag for smoke-detector state.
- **`core/Config.h`** — added `smokeDetectorRadius`,
  `smokeDetectorSmokeThreshold`.
- **`simulation/Robot.h/.cpp`** — replaced single-stage `rescueVictim()`
  with `pickUpVictim()`/`dropOffVictim()`/`isCarryingVictim()`.
  `victimsSaved` now only increments on drop-off, not pickup.
- **`simulation/VictimManager.h/.cpp`** — `rescue()` split into
  `pickUp()` (clears the victim cell, marks robot carrying) and
  `dropOff()` (credits the rescue).
- **`simulation/Simulation.h/.cpp`** — target priority gained a new
  tier: if the robot is carrying a victim, it heads straight for the
  nearest Exit before anything else (except battery/water survival
  checks, which still win). Arrival logic now does pickup vs. drop-off
  instead of one-shot rescue. `SmokeDetectorSystem::updateTick()` runs
  every tick alongside fire/smoke in `advanceWorld()`. New
  `TickStatus::VictimPickedUp` distinct from `VictimRescued` (which now
  specifically means "delivered to Exit").
- **`gui/MainWindow.h/.cpp`** — this is where the biggest behavioral
  change lives. See §1a.
- **`gui/GridWidget.cpp`** — `SmokeDetector` cells render with a base
  color and pulse a red ring when `alerted()`.

### 1a. The Reset/Generate Map behavioral change (important)

Before Phase 4, "Reset" wiped the grid to empty. That's actively
counterproductive once you want to compare algorithms on the same
scenario. Now:

- **`Generate Map`** (new toolbar button + sidebar button) — runs
  `MapGenerator`, populates the grid with a brand new random layout,
  and saves it as the **baseline** (`MainWindow::m_baselineGrid` +
  `m_baselineStart`).
- **`Reset`** — restores the baseline (`m_grid = m_baselineGrid`) and
  resets the robot to the baseline start position. The map itself is
  untouched, so you can immediately switch the Algorithm dropdown and
  hit Play again on the *exact same* scenario — the fire/smoke/victim
  state that accumulated during the previous run reverts, but the walls,
  victim positions, station positions, etc. do not change.
- **`New Grid`** (existing rows/cols spin boxes + button) — still wipes
  to a blank canvas at the chosen size, for people who want to hand-paint
  a scenario from scratch. Manual paint edits (left/right-click on the
  grid) now also update the baseline immediately, so Reset preserves
  hand-tweaks instead of discarding them.
- The app now **opens with a freshly generated map** instead of an empty
  grid with a robot parked at dead center.

### 1b. MapGenerator (the core of this phase)

`MapGenerator::generate()`:
1. Clears the grid.
2. Grows wall clusters via a short random walk per cluster (organic
   blobs rather than uniform noise, which tends to over-block passages).
3. Picks a random Empty cell for the robot start.
4. Places, in order — Exit(s), RechargeStation(s), Water cell(s),
   Victim(s), SmokeDetector(s), Fire source(s) — each via
   `placeAmenities()`, which tries to find an Empty cell at least
   `minAmenityDistance` (Manhattan) from every previously placed point.
   If it can't find one at that distance after 200 attempts, it
   progressively relaxes the requirement (`minDistance - 1`, `- 2`, ...
   down to 0) rather than failing outright, so generation always
   terminates even on crowded/small grids.
5. Runs a BFS connectivity check: every Victim/RechargeStation/Water/
   Exit cell must be reachable from the robot start (Fire and
   SmokeDetector cells are exempt — nothing needs to path to them). If
   not fully connected, the whole thing regenerates from scratch (new
   wall layout, new positions) up to 15 times before giving up and
   returning `fullyConnected = false` (MainWindow surfaces this in the
   status bar so you know to hit Generate Map again).

`Options::defaultsForGridSize()` scales all the counts (wall clusters,
victims, fire sources, etc.) to the grid's area so a 10x10 grid isn't
swamped with amenities and a 60x60 grid isn't nearly empty.

### 1c. SmokeDetectorSystem

Per your clarification during scoping ("sensor cell that reveals danger
in a radius as a visual aid"): each tick, every `SmokeDetector` cell
checks a Chebyshev-radius neighborhood (`Config::smokeDetectorRadius`,
default 3) for either a `Fire` cell or smoke intensity above
`Config::smokeDetectorSmokeThreshold`. If found, `Cell::alerted` is set
true and `GridWidget` draws a red ring on that cell. This deliberately
does **not** feed into `Cell::movementCost()` — it's a warning light,
not a new cost factor (that's already handled by the fire/smoke values
themselves).

---

## 2. Verification Performed

### Build
```bash
cd InfernoSim
rm -rf build && mkdir build && cd build
cmake .. && make -j$(nproc)   # 100% build, zero warnings, zero errors
QT_QPA_PLATFORM=offscreen ./InfernoSim   # launched (now runs MapGenerator + connectivity check at startup), no crash
```

### Automated tests — 15 total, all passing, across three standalone (Qt-free) files

`tests/test_algorithms.cpp` (4, re-confirmed no regression):
BFS/DFS/IDDFS/A-Star/Dijkstra maze/unreachable/same-cell/fire-avoidance.

`tests/test_systems.cpp` (8, one new since Phase 3):
Fire spread, wall-blocking, smoke decay/propagation, battery recharge,
water refill/extinguish, **`testVictimManager` updated** to exercise
the new `pickUp()`/`dropOff()` split instead of the old one-shot
`rescue()`, and **`testSmokeDetectorAlertsOnNearbyFire`** (new) —
confirms a detector alerts when fire enters its radius and clears when
the fire is removed.

`tests/test_mapgen.cpp` (3, new):
1. **`testGeneratesAllAmenityTypes`** — confirms every amenity type
   (walls, victims, fire, recharge, water, exits, detectors) is
   actually present after generation, and the robot start lands on an
   Empty cell.
2. **`testConnectivityGuarantee`** — independently re-verifies (via its
   own separate BFS, not trusting `MapGenerator`'s internal check) that
   when the generator reports `fullyConnected`, every Victim/Recharge/
   Water/Exit cell really is reachable.
3. **`testDifferentSeedsProduceDifferentLayouts`** — two different
   seeds on identical grid size produced 56 differing cells out of 225,
   confirming layouts actually vary rather than converging on one
   pattern.

---

## 3. Known Deviations From the Original Spec (and why)

Carried over from Phases 1–3 (still accurate): CellRenderer/Theme/
Camera separation, AnalysisWindow, Logger/RandomGenerator utilities,
IDDFS recursion-depth caveat, fire-doesn't-threaten-victims decision,
smoke ignoring wall occlusion, binary charging/refilling dwell state,
robot-destruction as a dead end, `Metrics::successRate` unpopulated.

**New in Phase 4:**

1. **`CellType::Goal` was repurposed to mean "Exit"** rather than adding
   a brand new `CellType::Exit` value. The original SRS enum (§6) didn't
   anticipate two-stage rescue, and "Goal" already meant "a place the
   robot walks to" everywhere in the Phase 1–3 code — reusing it avoided
   touching every switch statement that already handles `CellType::Goal`
   correctly. If a future phase wants "wander to an arbitrary waypoint"
   and "carry a victim to the exit" to be visually/semantically distinct
   cell types, that's a clean, well-scoped addition (`CellType::Exit`
   alongside `Goal`), not a fix to this decision.
2. **`MapGenerator` is not in the original SRS class diagram at all** —
   it exists entirely because of your Phase 4 scoping request. It lives
   in `core/` (not `simulation/`) because it only touches `Grid`/`Config`
   and has no notion of ticks, robots, or algorithms — matching the same
   "Qt-free, dependency-light" placement logic used for `Grid`/`Cell`
   since Phase 1.
3. **Amenity spacing is best-effort, not guaranteed-exact.** The
   progressive distance relaxation (described in §1b) means a very
   crowded grid (tiny dimensions with high amenity counts) could still
   end up with things closer than `minAmenityDistance` intended. This
   was a deliberate choice — refusing to place an amenity at all would
   be worse than placing it a little closer than ideal. Not currently
   surfaced to the user (e.g., "you asked for spacing 5 but had to settle
   for 2 in three cases") — would be a reasonable enhancement if map
   quality ever becomes a support question.
4. **Only one robot start is tried per generation attempt before wall
   placement, not re-picked if amenities can't achieve full spacing
   around it.** If connectivity fails, the *entire* map (walls, start,
   everything) regenerates from scratch on the next attempt rather than
   keeping the walls and just re-rolling the start position. Simpler to
   reason about and test; a smarter "try new start before giving up on
   walls" strategy is a possible optimization if regeneration attempts
   start timing out in practice (15 attempts was comfortably sufficient
   in testing — didn't observe a single full-attempt exhaustion across
   dozens of test runs).
5. **Smoke detectors don't have a distinct sound/audio cue** (obviously
   — this is a grid renderer, not an audio engine) but also don't have
   any escalating visual urgency (e.g., faster pulsing as danger gets
   closer). The red ring is binary: alerted or not. Fine for the stated
   "visual aid" purpose; flagging in case a future phase wants graduated
   warning levels.
6. **Manual grid painting during an active (unpaused) simulation run
   updates the baseline immediately**, meaning if you paint while Play
   is running, Reset will restore to that mid-run edited state, not the
   state the map was in when you last hit Generate Map. This matches
   "Reset restores whatever the grid currently represents as ground
   truth" but could surprise someone who expected Reset to always mean
   "back to the last generated map specifically." Worth revisiting if
   it comes up in practice.

---

## 4. Prompt for Continuing in Phase 5

> We are building InfernoSim, a C++17/Qt6 autonomous fire-rescue-robot
> simulator, in phases. Phases 1 (core grid/GUI), 2 (pathfinding
> algorithms + Planner/Simulation extraction), 3 (fire/smoke/battery/
> water/victim systems), and 4 (procedural map generation with spaced-
> out amenities and connectivity guarantees, two-stage victim rescue via
> Exit cells, smoke detectors) are all complete, build clean via CMake
> with zero warnings, and have 15 passing standalone tests across
> `tests/test_algorithms.cpp` (4), `tests/test_systems.cpp` (8), and
> `tests/test_mapgen.cpp` (3). Read `docs/readPhase1.md` through
> `docs/readPhase4.md` for full details, especially each file's "Known
> Deviations" section.
>
> **Phase 5 goal**: the Analysis Window (SRS §19) — run every algorithm
> (BFS/DFS/IDDFS/A-Star/Dijkstra) on the *same* generated map back-to-back
> and compare them.
> 1. Add a "Run Comparison" mode: given the current baseline map
>    (`MainWindow::m_baselineGrid`/`m_baselineStart`), run a full
>    simulation to completion (all victims delivered to an Exit, or the
>    robot destroyed, or a tick-count cap reached) once per algorithm,
>    without rendering every tick to the GUI (headless/fast-forward) --
>    this needs a "run to completion" method on `Simulation` distinct
>    from the GUI's one-tick-at-a-time `tick()` used during Play/Step.
> 2. Populate `Metrics::successRate` (finally) -- a completed run is a
>    success if all victims were delivered before the robot was
>    destroyed or a tick cap was hit.
> 3. Store one `Metrics` snapshot per algorithm per completed run.
> 4. Build `gui/AnalysisWindow` (a new `QDialog` or second `QMainWindow`)
>    showing bar charts (nodes explored, execution time, victims saved,
>    distance travelled, ticks-to-completion) across the five algorithms
>    -- SRS §19 lists exactly these categories under "Analysis Window".
> 5. Add a menu action / toolbar button to open it.
> 6. Compile-check after every class you add, and add
>    `tests/test_comparison.cpp` (or extend an existing file) verifying
>    the headless "run to completion" path terminates and produces
>    sane `Metrics` before wiring anything into the GUI.
> 7. Write `docs/readPhase5.md` following the same structure as prior
>    phase docs.

---

## 5. Suggested Order for Phase 5 (internal checklist)

- [ ] `Simulation::runToCompletion(int maxTicks)` — headless loop, no
      GridWidget updates, returns a `Metrics` snapshot + success bool
- [ ] Populate `Metrics::successRate` logic
- [ ] `gui/AnalysisWindow.h/.cpp` — QDialog with bar charts (QPainter or
      Qt Charts if available; check before assuming Qt Charts is
      installed in this environment)
- [ ] "Run Comparison" toolbar/menu action in MainWindow that runs all
      5 algorithms on the current baseline map and opens AnalysisWindow
- [ ] `tests/test_comparison.cpp`
- [ ] Update `CMakeLists.txt`
- [ ] Full build + headless run after each new file
