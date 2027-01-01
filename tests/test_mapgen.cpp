#include <iostream>
#include <cassert>
#include <vector>
#include <cmath>
#include "core/Grid.h"
#include "core/MapGenerator.h"

void testGeneratesAllAmenityTypes() {
    Grid grid(20, 20);
    MapGenerator generator;
    MapGenerator::Options options = MapGenerator::Options::defaultsForGridSize(20, 20);
    options.seed = 12345;

    MapGenerator::Result result = generator.generate(grid, options);

    int wallCount = 0, victimCount = 0, fireCount = 0, rechargeCount = 0,
        waterCount = 0, exitCount = 0, detectorCount = 0;

    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            switch (grid.at(r, c).type()) {
                case CellType::Wall: ++wallCount; break;
                case CellType::Victim: ++victimCount; break;
                case CellType::Fire: ++fireCount; break;
                case CellType::RechargeStation: ++rechargeCount; break;
                case CellType::Water: ++waterCount; break;
                case CellType::Goal: ++exitCount; break;
                case CellType::SmokeDetector: ++detectorCount; break;
                default: break;
            }
        }
    }

    std::cout << "Generated: walls=" << wallCount << " victims=" << victimCount
              << " fire=" << fireCount << " recharge=" << rechargeCount
              << " water=" << waterCount << " exits=" << exitCount
              << " detectors=" << detectorCount
              << " fullyConnected=" << result.fullyConnected << "\n";

    assert(wallCount > 0 && "Should place some walls");
    assert(victimCount > 0 && "Should place at least one victim");
    assert(fireCount > 0 && "Should place at least one fire source");
    assert(rechargeCount > 0 && "Should place at least one recharge station");
    assert(waterCount > 0 && "Should place at least one water cell");
    assert(exitCount > 0 && "Should place at least one exit");
    assert(detectorCount > 0 && "Should place at least one smoke detector");
    assert(grid.at(result.robotStart.first, result.robotStart.second).type() == CellType::Empty
           && "Robot start must be on an Empty cell");

    std::cout << "testGeneratesAllAmenityTypes: PASSED\n";
}

void testConnectivityGuarantee() {
    Grid grid(15, 15);
    MapGenerator generator;
    MapGenerator::Options options = MapGenerator::Options::defaultsForGridSize(15, 15);
    options.seed = 777;

    MapGenerator::Result result = generator.generate(grid, options);

    // If the generator reports fullyConnected, every Victim/Recharge/
    // Water/Exit cell must actually be reachable via BFS from start --
    // re-verify independently here rather than trusting the generator's
    // own internal check blindly.
    if (result.fullyConnected) {
        std::vector<std::vector<bool>> visited(grid.rows(), std::vector<bool>(grid.cols(), false));
        std::vector<std::pair<int,int>> stack = {result.robotStart};
        visited[result.robotStart.first][result.robotStart.second] = true;
        while (!stack.empty()) {
            auto current = stack.back();
            stack.pop_back();
            for (auto& n : grid.neighbors(current.first, current.second)) {
                if (!visited[n.first][n.second]) {
                    visited[n.first][n.second] = true;
                    stack.push_back(n);
                }
            }
        }
        for (int r = 0; r < grid.rows(); ++r) {
            for (int c = 0; c < grid.cols(); ++c) {
                CellType t = grid.at(r, c).type();
                if (t == CellType::Victim || t == CellType::RechargeStation ||
                    t == CellType::Water || t == CellType::Goal) {
                    assert(visited[r][c] && "Reported-connected map must have all key amenities reachable");
                }
            }
        }
    }
    std::cout << "testConnectivityGuarantee: PASSED (fullyConnected=" << result.fullyConnected << ")\n";
}

void testDifferentSeedsProduceDifferentLayouts() {
    Grid gridA(15, 15), gridB(15, 15);
    MapGenerator generator;
    MapGenerator::Options optionsA = MapGenerator::Options::defaultsForGridSize(15, 15);
    optionsA.seed = 1;
    MapGenerator::Options optionsB = optionsA;
    optionsB.seed = 2;

    generator.generate(gridA, optionsA);
    generator.generate(gridB, optionsB);

    int differences = 0;
    for (int r = 0; r < 15; ++r) {
        for (int c = 0; c < 15; ++c) {
            if (gridA.at(r, c).type() != gridB.at(r, c).type()) {
                ++differences;
            }
        }
    }
    assert(differences > 0 && "Different seeds should produce different layouts");
    std::cout << "testDifferentSeedsProduceDifferentLayouts: PASSED (" << differences << " cells differ)\n";
}

int main() {
    testGeneratesAllAmenityTypes();
    testConnectivityGuarantee();
    testDifferentSeedsProduceDifferentLayouts();
    std::cout << "\nALL MAPGEN TESTS PASSED\n";
    return 0;
}
