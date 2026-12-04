#include "rescuegrid/CityGrid.h"
#include "rescuegrid/EvacuationPlanner.h"
#include "rescuegrid/RoutePlanner.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

void benchmarkRoutePlanning() {
    constexpr int gridSize = 80;
    constexpr int queryCount = 300;

    rescuegrid::CityGrid grid(gridSize, gridSize);
    for (int row = 0; row < gridSize; ++row) {
        if (row != gridSize / 2) {
            grid.setTraversable(rescuegrid::Position(gridSize / 2, row), false);
        }
    }

    const rescuegrid::RoutePlanner planner(grid);
    std::size_t totalRouteCells = 0;
    const auto startTime = Clock::now();
    for (int query = 0; query < queryCount; ++query) {
        const rescuegrid::Position start(0, query % gridSize);
        const rescuegrid::Position goal(gridSize - 1, (query * 17) % gridSize);
        totalRouteCells += planner.findShortestPath(start, goal).size();
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - startTime).count();

    std::cout << "Route planning\n"
              << "  Grid: " << gridSize << " x " << gridSize << " with a partition wall and one opening\n"
              << "  Queries: " << queryCount << "\n"
              << "  Route cells returned: " << totalRouteCells << "\n"
              << "  Total time: " << elapsed << " ms\n"
              << "  Average: " << elapsed * 1000.0 / queryCount << " us/query\n\n";
}

void benchmarkEvacuationPlanning() {
    constexpr int gridSize = 75;
    constexpr int requestCount = 40;
    constexpr int shelterCount = 8;
    constexpr int repetitions = 5;

    rescuegrid::CityGrid grid(gridSize, gridSize);
    const rescuegrid::EvacuationPlanner planner(grid);
    std::vector<rescuegrid::EvacuationRequest> requests;
    std::vector<rescuegrid::Shelter> shelters;
    requests.reserve(requestCount);
    shelters.reserve(shelterCount);

    for (int index = 0; index < requestCount; ++index) {
        requests.push_back({"REQ-" + std::to_string(index),
                            rescuegrid::Position(index % 50, (index * 7) % 50),
                            static_cast<std::size_t>(10 + index % 6)});
    }
    for (int index = 0; index < shelterCount; ++index) {
        shelters.push_back({"SHELTER-" + std::to_string(index),
                            rescuegrid::Position(65, index * 8), 100});
    }

    std::size_t totalAssigned = 0;
    std::size_t totalAssignments = 0;
    const auto startTime = Clock::now();
    for (int repetition = 0; repetition < repetitions; ++repetition) {
        const rescuegrid::EvacuationPlan plan = planner.createPlan(requests, shelters);
        totalAssigned += plan.totalEvacueesAssigned;
        totalAssignments += plan.assignments.size();
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - startTime).count();

    std::cout << "Evacuation allocation\n"
              << "  Grid: " << gridSize << " x " << gridSize << "\n"
              << "  Requests: " << requestCount << ", shelters: " << shelterCount
              << ", repetitions: " << repetitions << "\n"
              << "  Average evacuees assigned: " << totalAssigned / repetitions << "\n"
              << "  Average assignments: " << totalAssignments / repetitions << "\n"
              << "  Total time: " << elapsed << " ms\n"
              << "  Average: " << elapsed / repetitions << " ms/plan\n";
}

} // namespace

int main() {
    std::cout << "RescueGrid performance benchmarks\n"
              << std::fixed << std::setprecision(3);
    benchmarkRoutePlanning();
    benchmarkEvacuationPlanning();
    return 0;
}
