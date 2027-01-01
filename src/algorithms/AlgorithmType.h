#pragma once

enum class AlgorithmType {
    BFS,
    DFS,
    IDDFS,
    AStar,
    Dijkstra
};

inline const char* algorithmTypeToString(AlgorithmType type) {
    switch (type) {
        case AlgorithmType::BFS:      return "BFS";
        case AlgorithmType::DFS:      return "DFS";
        case AlgorithmType::IDDFS:    return "IDDFS";
        case AlgorithmType::AStar:    return "A*";
        case AlgorithmType::Dijkstra: return "Dijkstra";
    }
    return "Unknown";
}
