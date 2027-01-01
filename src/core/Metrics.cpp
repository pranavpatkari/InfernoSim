#include "Metrics.h"
#include <sstream>

Metrics::Metrics() {
    reset();
}

void Metrics::reset() {
    nodesExplored = 0;
    executionTimeMs = 0.0;
    memoryBytes = 0;
    distanceTravelled = 0.0;
    batteryUsed = 0.0;
    waterUsed = 0.0;
    victimsSaved = 0;
    fireCells = 0;
    smokeCells = 0;
    successRate = 0.0;
}

std::string Metrics::toString() const {
    std::ostringstream oss;
    oss << "Nodes: " << nodesExplored
        << " | Dist: " << distanceTravelled
        << " | Battery used: " << batteryUsed
        << " | Water used: " << waterUsed
        << " | Victims: " << victimsSaved;
    return oss.str();
}
