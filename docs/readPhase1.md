# InfernoSim — Phase 1: Core Grid + GUI Skeleton

## Status: ✅ Complete, compiles clean, verified to launch (offscreen headless test)

---

## 1. What Was Built

Phase 1 delivers a minimal but *fully working, end-to-end* vertical slice of
InfernoSim: a real Qt6 GUI, a real Grid/Cell data model, and a Robot that
can be watched moving on screen. Nothing here is a stub that merely
compiles — every class does something and the app runs.

### Files created

```
InfernoSim/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── CellType.h        (enum: Empty, Wall, Fire, Smoke, Victim,
│   │   │                       Water, RechargeStation, Robot, Goal, Path)
│   │   ├── Cell.h / Cell.cpp
│   │   ├── Grid.h / Grid.cpp
│   │   ├── Config.h          (header-only defaults struct)
│   │   └── Metrics.h / Metrics.cpp
│   ├── simulation/
│   │   └── Robot.h / Robot.cpp
│   └── gui/
│       ├── MainWindow.h / MainWindow.cpp
│       └── GridWidget.h / GridWidget.cpp
├── resources/   (empty, reserved)
├── assets/      (empty, reserved)
├── docs/
│   └── readPhase1.md   <- this file
└── tests/       (empty, reserved for Phase 6+)
```

### What each piece does right now

- **Cell** — holds `type`, `heat`, `smoke`, `fireLevel`, `visited`,
  `water`, `victimPresent`, `robotPresent`. `movementCost()` already
  factors in fire/smoke so Phase 2's A*/Dijkstra can use it directly as
  an edge weight. Walls return `-1.0` (sentinel for "not traversable").
- **Grid** — owns a `vector<vector<Cell>>`, bounds-checked `at()`,
  `resize()`, `clear()`, and `neighbors(row, col)` which already filters
  to walkable 4-directional neighbors — ready for BFS/DFS/A* to consume
  in Phase 2 with no changes needed.
- **Config** — plain struct of tunable constants (grid size, cell pixel
  size, tick interval, fire spread probability, battery/water drain
  rates). Nothing hardcodes magic numbers elsewhere.
- **Metrics** — the full field list from SRS §18 (nodes explored,
  execution time, memory, distance, battery/water used, victims saved,
  fire/smoke cell counts, success rate), with `reset()` and `toString()`.
  Not wired into algorithms yet (there are none) but the shape is final.
- **Robot** (simulation layer) — position, battery, water, health, speed,
  victims saved, distance travelled, current path, current target.
  `stepToward(row, col)` moves one cell at a time (row-priority, then
  column — no diagonals) and drains battery. This is intentionally dumb
  in Phase 1: it does **not** avoid walls or fire. Real pathfinding
  arrives in Phase 2.
- **GridWidget** (QWidget) — paints every cell via `QPainter` using a
  color per `CellType`, draws the robot as a circle on top, and turns
  mouse clicks into edits: left-click paints the currently selected cell
  type, right-click erases to Empty.
- **MainWindow** (QMainWindow) — menu bar (File/Simulation/Help), toolbar
  (Play/Pause, Step, Reset, cell-type selector), a left dock sidebar
  (grid size spin boxes + "New Grid" button + instructions), a status bar
  (message label + live tick/battery/distance readout), and a `QTimer`
  driving `onTick()`.

### Current simulation loop (placeholder, by design)

On each tick, if the robot has reached its current target, a **new random
target** is chosen; then the robot takes one step toward it. This exists
purely so Play/Step/Reset are demonstrable end-to-end before real
pathfinding exists. **This random-walk logic lives in
`MainWindow::onTick()` and is explicitly temporary** — see Known
Deviations below.

---

## 2. Verification Performed

```bash
cd InfernoSim/build
cmake .. -DCMAKE_BUILD_TYPE=Debug   # configured clean
make -j$(nproc)                      # 100% build, zero warnings, zero errors
QT_QPA_PLATFORM=offscreen ./InfernoSim   # launched and ran without crashing
```

Toolchain confirmed installed in this environment: `cmake 3.28.3`,
`qt6-base-dev 6.4.2`, `g++ 13.3.0` (C++17).

To run with a real display (outside this headless container):
```bash
cd InfernoSim/build
cmake .. && make -j$(nproc)
./InfernoSim
```

---

## 3. Known Deviations From the Original Spec (and why)

1. **Grid/Cell/Algorithms are Qt-free on purpose.** The spec's class
   diagram doesn't mandate this, but keeping `core/` and (future)
   `algorithms/` free of `<QtWidgets>` includes means they can be unit
   tested with plain `assert`/gtest later without linking Qt, and reused
   if the rendering layer ever changes. `Grid::neighbors()` returns
   `std::vector<std::pair<int,int>>`, not `QPoint`.
2. **No `Simulation` or `Planner` class yet.** The SRS data-flow diagram
   (§4) shows `MainWindow → Simulation → Planner → Algorithm`.
   Phase 1's `MainWindow::onTick()` currently plays the role of
   `Simulation` directly (with random-walk instead of a real Planner).
   **This must be refactored in Phase 2**: extract a `Simulation` class
   that owns the tick loop and a `Planner` class that Simulation asks for
   a path, so MainWindow goes back to being a thin GUI shell per SOLID/
   single-responsibility from SRS §23.
3. **FireSystem, SmokeSystem, BatterySystem, WaterSystem, VictimManager
   do not exist yet.** Robot currently drains its own battery inline.
   These become their own classes in Phase 3 (per SRS §8–10).
4. **CellRenderer / Theme / Camera do not exist yet.** `GridWidget`
   currently does its own painting and color selection inline
   (`colorForCell()`). SRS §17 wants a separate rendering pipeline
   (`Grid → Camera → Renderer → QPainter → Screen`). This should be
   extracted once panning/zooming (Camera) is actually needed — doing it
   now would be premature abstraction for a grid that doesn't yet pan.
5. **AnalysisWindow, Logger, RandomGenerator utility classes**: not
   started. Reserved for Phase 5 (analysis/metrics UI) and Phase 6+
   (utilities/logging cleanup).
6. **CellType::Robot is defined but currently unused for painting** — the
   robot is drawn as an overlay circle, not by setting a cell's type to
   `Robot`, since a robot moving across cells shouldn't permanently alter
   underlying terrain. This CellType is kept for potential
   editor "place starting robot position" use in a later phase.

None of these are bugs — they're intentional sequencing decisions so
each phase adds one coherent layer without refactoring under time
pressure later. Phase 2 explicitly begins with the `Simulation`/`Planner`
extraction (deviation #2).

---

## 4. Prompt for Continuing in Phase 2

Use this as the handoff prompt to continue the project (with another AI
session or a fresh context):

> We are building InfernoSim, a C++17/Qt6 autonomous fire-rescue-robot
> simulator, in phases. Phase 1 (core Grid/Cell/Config/Metrics, a Robot
> with dumb straight-line movement, and a working Qt6 MainWindow +
> GridWidget with paint/erase/play/pause/step/reset) is complete, builds
> clean via CMake, and runs. Read `docs/readPhase1.md` for full details
> and the list of intentional deviations from the original spec.
>
> **Phase 2 goal**: implement the `algorithms/` layer (BFS, DFS, IDDFS,
> A*, Dijkstra) operating on the existing `Grid`/`Cell` classes (do not
> change their public interfaces — `Grid::neighbors()` and
> `Cell::movementCost()` were designed for this), plus a `Planner` class
> and a `Simulation` class that:
> 1. Extracts the tick-loop responsibility out of `MainWindow::onTick()`
>    into a new `Simulation` class (MainWindow should only forward
>    Play/Pause/Step/Reset button clicks to it and call `update()` on
>    GridWidget afterward — see deviation #2 in readPhase1.md).
> 2. Adds a `Planner` class that `Simulation` asks for a path to a given
>    target using the currently-selected algorithm.
> 3. Wires the toolbar's cell-type combo box's sibling — add a new
>    "Algorithm" combo box (BFS/DFS/IDDFS/A*/Dijkstra) to MainWindow's
>    toolbar, and have Simulation use whichever is selected.
> 4. Replaces the Phase 1 random-target placeholder with: robot paths to
>    the nearest `CellType::Victim` cell if one exists, else to
>    `CellType::Goal` if one exists, else keep the random-walk fallback.
> 5. Starts populating `Metrics` (nodesExplored, executionTimeMs) from
>    each algorithm run and displays it in the status bar.
> 6. Compile-check after every class you add (`cmake --build build`),
>    the way Phase 1 did — do not batch all algorithms before testing.
>
> Write `docs/readPhase2.md` at the end following the same structure as
> `readPhase1.md` (What Was Built / Verification Performed / Known
> Deviations / Prompt for Phase 3).

---

## 5. Suggested Order for Phase 2 (internal checklist)

- [ ] `algorithms/PathfindingAlgorithm.h` — small interface/base so
      Planner can hold a `unique_ptr<PathfindingAlgorithm>` and swap
      algorithms without `if/else` chains.
- [ ] `algorithms/BFS.cpp`, `DFS.cpp`, `IDDFS.cpp`, `AStar.cpp`,
      `Dijkstra.cpp`
- [ ] `simulation/Planner.h/.cpp`
- [ ] `simulation/Simulation.h/.cpp` (owns Grid*, Robot*, Metrics*,
      current algorithm choice; exposes `tick()`, `setTarget()`,
      `reset()`)
- [ ] Refactor `MainWindow` to delegate to `Simulation`
- [ ] Add Algorithm selector to toolbar
- [ ] Update CMakeLists.txt `SOURCES`/`HEADERS` for new files
- [ ] Build + run headless smoke test after each new file, same as
      Phase 1
