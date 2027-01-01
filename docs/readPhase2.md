# InfernoSim — Phase 2: Pathfinding Algorithms + Simulation/Planner Extraction

## Status: ✅ Complete, compiles clean, verified to launch, algorithm correctness verified with a standalone test suite

---

## 1. What Was Built

Phase 2 delivers the `algorithms/` layer from the SRS (§11–15) and fixes
the architectural gap flagged in `readPhase1.md` deviation #2: the tick
loop has been extracted out of `MainWindow` into a proper
`Simulation`/`Planner` pair, so MainWindow is now the thin GUI shell the
spec's coding standards (§23, SOLID / single responsibility) call for.

### Files added

```
InfernoSim/
├── src/
│   ├── algorithms/
│   │   ├── PathResult.h            (shared return type: path, nodesExplored, found)
│   │   ├── AlgorithmType.h         (enum: BFS, DFS, IDDFS, AStar, Dijkstra)
│   │   ├── PathfindingAlgorithm.h  (strategy-pattern interface)
│   │   ├── PathReconstruct.h       (shared cameFrom-walkback helper)
│   │   ├── BFS.h / BFS.cpp
│   │   ├── DFS.h / DFS.cpp
│   │   ├── IDDFS.h / IDDFS.cpp
│   │   ├── AStar.h / AStar.cpp
│   │   └── Dijkstra.h / Dijkstra.cpp
│   └── simulation/
│       ├── Planner.h / Planner.cpp     (NEW)
│       └── Simulation.h / Simulation.cpp (NEW)
└── tests/
    └── test_algorithms.cpp         (standalone correctness suite, see §2)
```

### Files modified

- **`gui/MainWindow.h/.cpp`** — no longer contains any pathfinding or
  target-selection logic. Constructor now builds a `Simulation` member.
  `onTick()`/`onReset()`/`onNewGrid()` just call into `m_simulation` and
  repaint. Added an **Algorithm** combo box to the toolbar
  (A-Star/Dijkstra/BFS/DFS/IDDFS) wired to `Simulation::setAlgorithm()`.
  Status bar now shows algorithm name, nodes explored, and planning time.
- **`gui/GridWidget.h/.cpp`** — added `setOverlayPath()` /
  `setOverlayTarget()`. The planned path renders as translucent blue
  tiles and the current target as a pink outline, purely as a visual
  overlay — **no Cell type is ever mutated for this**, so painting a path
  doesn't corrupt grid state for the next planning cycle.
- **`CMakeLists.txt`** — all new files added to `SOURCES`/`HEADERS`.

### What each new class does

- **`PathfindingAlgorithm`** — abstract interface (`findPath`, `name`).
  Every algorithm keeps its own local `visited`/`cameFrom` bookkeeping
  (`std::vector<std::vector<...>>`) rather than touching `Cell::visited`,
  so running an algorithm has zero side effects on the Grid. `Cell`'s
  `visited` flag remains unused — reserved for a future "show explored
  nodes" renderer overlay, not needed yet.
- **`BFS`** — unweighted shortest path, queue-based.
- **`DFS`** — iterative (stack-based, not recursive) to avoid stack
  overflow on large grids; explores deep before wide, does **not**
  guarantee shortest path (by design — it exists for algorithm
  comparison in the future Analysis Window).
- **`IDDFS`** — repeated depth-limited DFS with increasing depth cap.
  **This one IS recursive** (`depthLimitedDFS`), matching the SRS §13
  pseudocode. See Known Deviations for the resulting grid-size caveat.
- **`AStar`** — priority-queue best-first search, Manhattan-distance
  heuristic, uses `Cell::movementCost()` as edge weight — meaning it
  already routes around fire/smoke, not just walls, without any
  Phase-3-specific code (`movementCost()` was designed for this back in
  Phase 1).
- **`Dijkstra`** — same shape as A-Star but with zero heuristic (uniform
  cost search). Kept as a separate class rather than "A-Star with h=0"
  internally, per the SRS class diagram wanting them as distinct classes
  for the future Analysis Window's algorithm-ranking comparison.
- **`Planner`** — Strategy-pattern holder. `setAlgorithm()` swaps which
  concrete algorithm object it owns (`std::unique_ptr<PathfindingAlgorithm>`).
  `plan()` is the only entry point `Simulation` calls.
- **`Simulation`** — **this is the class that used to be missing.** Owns
  the actual tick semantics:
  1. If the current path is exhausted/empty, compute a new target:
     nearest `CellType::Victim` → nearest `CellType::Goal` → random
     walkable cell (Phase 1's original fallback, preserved).
  2. Ask `Planner` for a path from the robot's current cell to that
     target, timing the call and recording `nodesExplored`/
     `executionTimeMs` into `Metrics`.
  3. Advance the robot one step along the path per tick.
  4. If the robot lands on a `Victim` cell, rescue it (increments
     `Robot::victimsSaved`, clears the cell to `Empty`, forces
     replanning next tick).
  5. Returns a `TickStatus` enum (`Moved`/`VictimRescued`/
     `NoPathFound`/`BatteryDepleted`/`Idle`) so MainWindow can show an
     appropriate status message without knowing simulation internals.

---

## 2. Verification Performed

### Build
```bash
cd InfernoSim
rm -rf build && mkdir build && cd build
cmake .. && make -j$(nproc)   # 100% build, zero warnings, zero errors
QT_QPA_PLATFORM=offscreen ./InfernoSim   # launched, stayed alive, no crash
```

### Algorithm correctness (separate from the GUI build)
`tests/test_algorithms.cpp` is a standalone program — it links only
`core/` + `algorithms/` (no Qt needed at all, confirming those layers
really are framework-independent as intended). It is **not** wired into
the CMake app target yet (that's a Phase 6+ testing-infrastructure task);
compile and run it directly:

```bash
g++ -std=c++17 -Isrc -o test_algorithms \
  tests/test_algorithms.cpp \
  src/core/Grid.cpp src/core/Cell.cpp src/core/Metrics.cpp \
  src/algorithms/BFS.cpp src/algorithms/DFS.cpp src/algorithms/IDDFS.cpp \
  src/algorithms/AStar.cpp src/algorithms/Dijkstra.cpp
./test_algorithms
```

Four test cases, all passing:
1. **`testMaze`** — 5x5 grid with a wall forcing a detour through one
   gap. Confirms BFS/A-Star/Dijkstra all agree on the optimal path
   length (13 cells), DFS/IDDFS find *a* valid path (DFS explored a
   longer 17-cell route, as expected for unweighted DFS), and every
   algorithm's path only takes single 4-directional steps and never
   crosses a Wall cell.
2. **`testUnreachable`** — fully sealed wall column: BFS/A-Star/Dijkstra
   all correctly report `found == false` with an empty path, rather than
   hanging or returning garbage.
3. **`testSameCell`** — start == goal returns a valid 1-cell path
   immediately.
4. **`testFireAvoidance`** — a direct 5-cell route runs through 3 heavy
   fire cells; A-Star correctly detours around it (confirmed
   `wentThroughFire == false`) because `movementCost()` makes the fire
   route more expensive than the 2-cell-longer detour. This confirms the
   Phase 1 decision to bake fire/smoke cost into `Cell::movementCost()`
   pays off immediately for A-Star/Dijkstra with no extra plumbing.

---

## 3. Known Deviations From the Original Spec (and why)

Carried over from Phase 1 (still accurate): FireSystem, SmokeSystem,
BatterySystem, WaterSystem, VictimManager, CellRenderer/Theme/Camera,
AnalysisWindow, Logger/RandomGenerator utilities — still not started,
still reserved for Phases 3/5/6.

**New in Phase 2:**

1. **IDDFS is recursive**, matching the SRS pseudocode exactly, which
   means its call stack depth equals the current search `limit`. On the
   default 20x20 grid (max theoretical limit 400) this is fine. On a
   very large custom grid (e.g. 100x100 = 10,000 max limit) a worst-case
   IDDFS run could risk a stack overflow before ever finding the goal.
   Not fixed now because the default and realistically-sized grids never
   approach this; flagging it here so Phase 3+ knows to convert it to an
   explicit stack if large-grid support becomes a real requirement.
2. **DFS is deliberately non-recursive** (unlike IDDFS) specifically to
   avoid the same risk on the algorithm most likely to explore deeply
   into a maze-like grid. This is an intentional inconsistency between
   the two "backtracking-style" algorithms — noted so it doesn't look
   like an oversight.
3. **The path overlay in GridWidget never touches `CellType::Path`.**
   The enum value exists (SRS §6) but Phase 2 renders the planned path
   as a widget-level overlay instead of mutating cells to
   `CellType::Path`, because doing the latter would make the path
   "sticky" terrain that then affects the *next* planning call's
   `Grid::neighbors()`/`isWalkable()` results. If a future phase wants
   `CellType::Path` to actually mean something (e.g. a placeable
   waypoint the user pins down), that's a deliberate new feature, not a
   fix to this decision.
4. **`Simulation` recomputes the entire path from scratch every time the
   robot reaches a victim or exhausts its path**, rather than doing
   incremental/replanning-only-when-blocked. This is correct and simple
   for Phase 2's static-obstacle world. Once Phase 3 adds a *spreading*
   FireSystem, a stale path could become invalid mid-traversal (walking
   into a cell that caught fire since the path was planned) — Phase 3
   should add a "is my current path still safe" check each tick before
   blindly stepping, not just when the path list runs out.
5. **`Metrics::successRate`, `Metrics::fireCells`, `Metrics::smokeCells`**
   are still unpopulated — they need FireSystem/SmokeSystem (Phase 3) to
   mean anything.

---

## 4. Prompt for Continuing in Phase 3

> We are building InfernoSim, a C++17/Qt6 autonomous fire-rescue-robot
> simulator, in phases. Phase 1 (core Grid/Cell/Config/Metrics + Qt6 GUI
> skeleton) and Phase 2 (BFS/DFS/IDDFS/A-Star/Dijkstra algorithms, a
> Planner, and a Simulation class extracted out of MainWindow so
> MainWindow is a thin GUI shell) are both complete, build clean via
> CMake with zero warnings, and have been runtime-verified (headless
> launch test + a standalone algorithm-correctness test suite in
> `tests/test_algorithms.cpp`, all passing). Read `docs/readPhase1.md`
> and `docs/readPhase2.md` for full details, especially the "Known
> Deviations" sections — Phase 3 needs to address deviation #4 from
> Phase 2 (stale-path invalidation once fire spreads).
>
> **Phase 3 goal**: implement `simulation/FireSystem`, `SmokeSystem`,
> `BatterySystem`, `WaterSystem`, and `VictimManager` per SRS §8–10,
> wired into `Simulation::tick()`:
> 1. `FireSystem::spreadTick(Grid&)` — per SRS §8 pseudocode: each Fire
>    cell has a probability (`Config::fireSpreadProbability`) of
>    igniting each empty neighbor per tick, increasing that neighbor's
>    `heat`/`fireLevel`.
> 2. `SmokeSystem::spreadTick(Grid&)` — expands smoke radius from fire
>    cells per `Config::smokeSpreadRadius`, per SRS §9.
> 3. Before `Simulation::tick()` steps the robot, call
>    `FireSystem::spreadTick()` and `SmokeSystem::spreadTick()` (order
>    matters: fire before smoke, matching the SRS §15 tick pipeline:
>    Robot Move → Fire Spread → Smoke Spread → Battery Update → Water
>    Update → Rescue Check → Metrics → Renderer — note the SRS actually
>    lists Robot Move *first*, before Fire Spread; keep that order).
> 4. Add the stale-path check flagged in readPhase2.md deviation #4:
>    before stepping along `m_path[m_pathIndex]`, verify that cell is
>    still walkable and not now on fire; if not, force a replan instead
>    of stepping into it.
> 5. `WaterSystem` — robot extinguishes fire in its current cell if
>    adjacent/on a Fire cell and has water > 0, per SRS §10 pseudocode
>    ("If Fire: Extinguish"). Drains `Robot`'s water via
>    `Config::waterUsagePerExtinguish`.
> 6. Add a "New Fire" paint option to MainWindow's cell-type combo (may
>    already exist from Phase 1 — verify) and a toolbar/sidebar control
>    to trigger `FireSystem::spreadTick()` interval independent of robot
>    movement speed if the SRS's "every N ticks" language implies a
>    different cadence than robot movement ticks.
> 7. Start populating `Metrics::fireCells`/`smokeCells`/`successRate`.
> 8. Compile-check after every class you add
>    (`cmake --build build` from `InfernoSim/build`), the way Phases 1–2
>    did — do not batch everything before testing. Extend
>    `tests/test_algorithms.cpp` or add a new
>    `tests/test_fire_system.cpp` following the same standalone,
>    Qt-free, assert-based pattern to verify fire/smoke spread logic
>    before wiring it into the GUI.
>
> Write `docs/readPhase3.md` at the end following the same structure as
> `readPhase1.md`/`readPhase2.md`.

---

## 5. Suggested Order for Phase 3 (internal checklist)

- [ ] `simulation/FireSystem.h/.cpp`
- [ ] `simulation/SmokeSystem.h/.cpp`
- [ ] `simulation/BatterySystem.h/.cpp` (extract battery drain out of
      `Robot::stepToward` into its own class, or keep in Robot and just
      wire recharge-station logic here — decide based on SRS class
      diagram intent, document the choice)
- [ ] `simulation/WaterSystem.h/.cpp`
- [ ] `simulation/VictimManager.h/.cpp` (may subsume the victim-rescue
      logic currently inline in `Simulation::tick()` — extracting it
      keeps `Simulation` from re-accumulating responsibilities the way
      `MainWindow` did in Phase 1)
- [ ] Wire all five into `Simulation::tick()` in SRS §15 order
- [ ] Add stale-path safety check (Known Deviation #4 above)
- [ ] Update `CMakeLists.txt`
- [ ] `tests/test_fire_system.cpp` (or extend existing test file)
- [ ] Build + headless run after each new file
