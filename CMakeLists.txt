cmake_minimum_required(VERSION 3.16)
project(InfernoSim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

set(SOURCES
    src/main.cpp

    src/core/Cell.cpp
    src/core/Grid.cpp
    src/core/Metrics.cpp
    src/core/MapGenerator.cpp

    src/algorithms/BFS.cpp
    src/algorithms/DFS.cpp
    src/algorithms/IDDFS.cpp
    src/algorithms/AStar.cpp
    src/algorithms/Dijkstra.cpp

    src/simulation/Robot.cpp
    src/simulation/Planner.cpp
    src/simulation/Simulation.cpp
    src/simulation/FireSystem.cpp
    src/simulation/SmokeSystem.cpp
    src/simulation/BatterySystem.cpp
    src/simulation/WaterSystem.cpp
    src/simulation/VictimManager.cpp
    src/simulation/SmokeDetectorSystem.cpp

    src/gui/MainWindow.cpp
    src/gui/GridWidget.cpp
)

set(HEADERS
    src/core/CellType.h
    src/core/Cell.h
    src/core/Grid.h
    src/core/Config.h
    src/core/Metrics.h
    src/core/MapGenerator.h

    src/algorithms/PathResult.h
    src/algorithms/AlgorithmType.h
    src/algorithms/PathfindingAlgorithm.h
    src/algorithms/PathReconstruct.h
    src/algorithms/BFS.h
    src/algorithms/DFS.h
    src/algorithms/IDDFS.h
    src/algorithms/AStar.h
    src/algorithms/Dijkstra.h

    src/simulation/Robot.h
    src/simulation/Planner.h
    src/simulation/Simulation.h
    src/simulation/FireSystem.h
    src/simulation/SmokeSystem.h
    src/simulation/BatterySystem.h
    src/simulation/WaterSystem.h
    src/simulation/VictimManager.h
    src/simulation/SmokeDetectorSystem.h

    src/gui/MainWindow.h
    src/gui/GridWidget.h
)

add_executable(InfernoSim ${SOURCES} ${HEADERS})

target_link_libraries(InfernoSim PRIVATE Qt6::Widgets)

target_include_directories(InfernoSim PRIVATE src)
