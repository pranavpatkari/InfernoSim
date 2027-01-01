#include "Planner.h"
#include "../algorithms/BFS.h"
#include "../algorithms/DFS.h"
#include "../algorithms/IDDFS.h"
#include "../algorithms/AStar.h"
#include "../algorithms/Dijkstra.h"

Planner::Planner() : m_type(AlgorithmType::AStar) {
    rebuildAlgorithm();
}

void Planner::setAlgorithm(AlgorithmType type) {
    if (m_type == type && m_algorithm) {
        return;
    }
    m_type = type;
    rebuildAlgorithm();
}

void Planner::rebuildAlgorithm() {
    switch (m_type) {
        case AlgorithmType::BFS:      m_algorithm = std::make_unique<BFS>(); break;
        case AlgorithmType::DFS:      m_algorithm = std::make_unique<DFS>(); break;
        case AlgorithmType::IDDFS:    m_algorithm = std::make_unique<IDDFS>(); break;
        case AlgorithmType::AStar:    m_algorithm = std::make_unique<AStar>(); break;
        case AlgorithmType::Dijkstra: m_algorithm = std::make_unique<Dijkstra>(); break;
    }
}

PathResult Planner::plan(const Grid& grid, std::pair<int, int> start, std::pair<int, int> goal) {
    if (!m_algorithm) {
        rebuildAlgorithm();
    }
    return m_algorithm->findPath(grid, start, goal);
}
