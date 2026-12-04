#ifndef RESCUEGRID_SIMULATIONENGINE_H
#define RESCUEGRID_SIMULATIONENGINE_H

#include "rescuegrid/CityGrid.h"
#include "rescuegrid/RescueManager.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace rescuegrid {

/** Summary of automated work performed during one simulation tick. */
struct TickResult {
    std::size_t tick;
    std::vector<std::string> dispatchedIncidentIds;
    std::vector<std::string> waitingIncidentIds;
};

/**
 * @brief Advances discrete time and dispatches resources to eligible incidents.
 *
 * Reported incidents are considered in registration order. Incidents outside
 * the grid or on blocked cells remain reported; resource shortages also leave
 * later incidents waiting for a future tick.
 */
class SimulationEngine {
public:
    SimulationEngine(RescueManager& manager, CityGrid& cityGrid);

    TickResult step();
    std::size_t getTickCount() const;

private:
    RescueManager& m_manager;
    CityGrid& m_cityGrid;
    std::size_t m_tickCount;
    std::unordered_map<std::string, std::size_t> m_fireAgeTicks;

    void advanceFireHazards();
};

} // namespace rescuegrid

#endif // RESCUEGRID_SIMULATIONENGINE_H
