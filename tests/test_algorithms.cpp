#include <iostream>
#include <cassert>
#include "core/Grid.h"
#include "algorithms/BFS.h"
#include "algorithms/DFS.h"
#include "algorithms/IDDFS.h"
#include "algorithms/AStar.h"
#include "algorithms/Dijkstra.h"

// Verifies path length, reachability, and that BFS/A-Star/Dijkstra agree
// on optimal path length on an unweighted maze (no fire/smoke costs).
void testMaze() {
    // 5x5 grid, wall column at col=2 except one gap at row=4 (bottom row),
    // forcing a detour. Start (0,0), Goal (0,4).
    Grid grid(5, 5);
    for (int r = 0; r < 4; ++r) {
        grid.at(r, 2).setType(CellType::Wall);
    }
    // row 4, col 2 stays Empty -- the only gap.

    std::pair<int,int> start{0, 0};
    std::pair<int,int> goal{0, 4};

    BFS bfs;
    DFS dfs;
    IDDFS iddfs;
    AStar astar;
    Dijkstra dijkstra;

    PathResult bfsResult = bfs.findPath(grid, start, goal);
    PathResult dfsResult = dfs.findPath(grid, start, goal);
    PathResult iddfsResult = iddfs.findPath(grid, start, goal);
    PathResult astarResult = astar.findPath(grid, start, goal);
    PathResult dijkstraResult = dijkstra.findPath(grid, start, goal);

    assert(bfsResult.found && "BFS should find a path through the gap");
    assert(dfsResult.found && "DFS should find a path through the gap");
    assert(iddfsResult.found && "IDDFS should find a path through the gap");
    assert(astarResult.found && "A-Star should find a path through the gap");
    assert(dijkstraResult.found && "Dijkstra should find a path through the gap");

    // Expected shortest path length: must detour down to row 4 and back up.
    // (0,0)->(4,0)->(4,2)->(0,2)... actually shortest is via row4 col2 gap:
    // Manhattan-ish shortest path length (number of cells) should be same
    // for all three optimal algorithms.
    int expectedLen = static_cast<int>(bfsResult.path.size());
    std::cout << "BFS path length: " << bfsResult.path.size() << " nodesExplored=" << bfsResult.nodesExplored << "\n";
    std::cout << "DFS path length: " << dfsResult.path.size() << " nodesExplored=" << dfsResult.nodesExplored << "\n";
    std::cout << "IDDFS path length: " << iddfsResult.path.size() << " nodesExplored=" << iddfsResult.nodesExplored << "\n";
    std::cout << "A* path length: " << astarResult.path.size() << " nodesExplored=" << astarResult.nodesExplored << "\n";
    std::cout << "Dijkstra path length: " << dijkstraResult.path.size() << " nodesExplored=" << dijkstraResult.nodesExplored << "\n";

    assert(static_cast<int>(astarResult.path.size()) == expectedLen && "A-Star should match BFS optimal length (unweighted grid)");
    assert(static_cast<int>(dijkstraResult.path.size()) == expectedLen && "Dijkstra should match BFS optimal length (unweighted grid)");
    assert(static_cast<int>(dfsResult.path.size()) >= expectedLen && "DFS path should be at least as long as optimal");

    // Every returned path must start at `start` and end at `goal`.
    assert(bfsResult.path.front() == start && bfsResult.path.back() == goal);
    assert(astarResult.path.front() == start && astarResult.path.back() == goal);

    // Every consecutive pair in the path must be 4-directionally adjacent
    // (no diagonal jumps, no teleporting through walls).
    for (const auto* result : {&bfsResult, &dfsResult, &iddfsResult, &astarResult, &dijkstraResult}) {
        for (size_t i = 1; i < result->path.size(); ++i) {
            int dr = std::abs(result->path[i].first - result->path[i-1].first);
            int dc = std::abs(result->path[i].second - result->path[i-1].second);
            assert(dr + dc == 1 && "Path steps must be single 4-directional moves");
            assert(grid.at(result->path[i].first, result->path[i].second).isWalkable()
                   && "Path must never step on a Wall cell");
        }
    }

    std::cout << "testMaze: PASSED\n";
}

void testUnreachable() {
    // Fully sealed wall column, no gap -- goal must be unreachable.
    Grid grid(5, 5);
    for (int r = 0; r < 5; ++r) {
        grid.at(r, 2).setType(CellType::Wall);
    }

    std::pair<int,int> start{0, 0};
    std::pair<int,int> goal{0, 4};

    BFS bfs;
    AStar astar;
    Dijkstra dijkstra;

    PathResult bfsResult = bfs.findPath(grid, start, goal);
    PathResult astarResult = astar.findPath(grid, start, goal);
    PathResult dijkstraResult = dijkstra.findPath(grid, start, goal);

    assert(!bfsResult.found && "BFS must report unreachable when fully walled off");
    assert(!astarResult.found && "A-Star must report unreachable when fully walled off");
    assert(!dijkstraResult.found && "Dijkstra must report unreachable when fully walled off");
    assert(bfsResult.path.empty());

    std::cout << "testUnreachable: PASSED\n";
}

void testSameCell() {
    Grid grid(5, 5);
    BFS bfs;
    PathResult result = bfs.findPath(grid, {2,2}, {2,2});
    assert(result.found);
    assert(result.path.size() == 1);
    std::cout << "testSameCell: PASSED\n";
}

void testFireAvoidance() {
    // A-Star/Dijkstra should prefer the longer-but-cooler route over a
    // shorter route through fire, since movementCost() penalizes fire.
    Grid grid(3, 5);
    // Row 1 (middle) is the short direct route; set it on fire.
    grid.at(1, 1).setType(CellType::Fire);
    grid.at(1, 1).setFireLevel(5); // heavy fire = high movement cost
    grid.at(1, 2).setType(CellType::Fire);
    grid.at(1, 2).setFireLevel(5);
    grid.at(1, 3).setType(CellType::Fire);
    grid.at(1, 3).setFireLevel(5);

    std::pair<int,int> start{1, 0};
    std::pair<int,int> goal{1, 4};

    AStar astar;
    PathResult result = astar.findPath(grid, start, goal);
    assert(result.found);

    bool wentThroughFire = false;
    for (auto& node : result.path) {
        if (grid.at(node.first, node.second).type() == CellType::Fire) {
            wentThroughFire = true;
        }
    }
    std::cout << "testFireAvoidance: path length=" << result.path.size()
              << " wentThroughFire=" << wentThroughFire << "\n";
    // Detouring via row 0 or row 2 costs 2 extra steps but avoids fireLevel*2
    // penalty per fire cell (3 fire cells * 2 = 6 extra cost) -- so A-Star
    // should prefer detouring.
    assert(!wentThroughFire && "A-Star should route around heavy fire when a detour is cheaper");
    std::cout << "testFireAvoidance: PASSED\n";
}

int main() {
    testMaze();
    testUnreachable();
    testSameCell();
    testFireAvoidance();
    std::cout << "\nALL TESTS PASSED\n";
    return 0;
}
