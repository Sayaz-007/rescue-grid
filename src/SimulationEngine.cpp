#include "rescuegrid/SimulationEngine.h"
#include "rescuegrid/RoutePlanner.h"

#include <limits>
#include <stdexcept>
#include <queue>
#include <unordered_set>
#include <utility>

namespace rescuegrid {

SimulationEngine::SimulationEngine(RescueManager& manager, CityGrid& cityGrid)
    : m_manager(manager), m_cityGrid(cityGrid), m_tickCount(0) {}

TickResult SimulationEngine::step() {
    ++m_tickCount;

    TickResult result{m_tickCount, {}, {}};
    const RoutePlanner routePlanner(m_cityGrid);
    for (const auto& incident : m_manager.getIncidents()) {
        if (incident.getStatus() != IncidentStatus::Reported) {
            continue;
        }

        const Position& location = incident.getPosition();
        if (!m_cityGrid.contains(location) || !m_cityGrid.isTraversable(location)) {
            result.waitingIncidentIds.push_back(incident.getId());
            continue;
        }

        std::string selectedResponderId;
        std::string selectedVehicleId;
        std::size_t shortestCombinedDistance = std::numeric_limits<std::size_t>::max();

        for (const auto& responder : m_manager.getResponders()) {
            if (!responder.isAvailable()) {
                continue;
            }
            const std::vector<Position> responderRoute =
                routePlanner.findShortestPath(responder.getPosition(), location);
            if (responderRoute.empty()) {
                continue;
            }

            for (const auto& vehicle : m_manager.getVehicles()) {
                if (!vehicle.isAvailable()) {
                    continue;
                }
                const std::vector<Position> vehicleRoute =
                    routePlanner.findShortestPath(vehicle.getPosition(), location);
                if (vehicleRoute.empty()) {
                    continue;
                }

                const std::size_t combinedDistance = responderRoute.size() + vehicleRoute.size() - 2;
                if (combinedDistance < shortestCombinedDistance) {
                    shortestCombinedDistance = combinedDistance;
                    selectedResponderId = responder.getId();
                    selectedVehicleId = vehicle.getId();
                }
            }
        }

        if (selectedResponderId.empty() || selectedVehicleId.empty()) {
            result.waitingIncidentIds.push_back(incident.getId());
            continue;
        }

        try {
            m_manager.dispatchResources(incident.getId(), selectedResponderId, selectedVehicleId);
            result.dispatchedIncidentIds.push_back(incident.getId());
        } catch (const std::runtime_error&) {
            // The incident stays Reported and can be retried after resources return.
            result.waitingIncidentIds.push_back(incident.getId());
        }
    }

    advanceFireHazards();

    return result;
}

std::size_t SimulationEngine::getTickCount() const {
    return m_tickCount;
}

void SimulationEngine::advanceFireHazards() {
    std::unordered_set<std::string> activeFireIds;
    for (const auto& incident : m_manager.getIncidents()) {
        if (incident.getType() == IncidentType::Fire &&
            incident.getStatus() != IncidentStatus::Resolved) {
            activeFireIds.insert(incident.getId());
        }
    }

    for (auto it = m_fireAgeTicks.begin(); it != m_fireAgeTicks.end();) {
        if (activeFireIds.find(it->first) == activeFireIds.end()) {
            it = m_fireAgeTicks.erase(it);
        } else {
            ++it;
        }
    }

    for (const auto& incident : m_manager.getIncidents()) {
        if (activeFireIds.find(incident.getId()) == activeFireIds.end()) {
            continue;
        }

        const Position& origin = incident.getPosition();
        if (!m_cityGrid.contains(origin) || !m_cityGrid.isTraversable(origin)) {
            continue;
        }

        const std::size_t age = ++m_fireAgeTicks[incident.getId()];
        std::vector<std::vector<bool>> visited(
            static_cast<std::size_t>(m_cityGrid.getHeight()),
            std::vector<bool>(static_cast<std::size_t>(m_cityGrid.getWidth()), false));
        std::queue<std::pair<Position, std::size_t>> frontier;
        frontier.emplace(origin, 0);
        visited[static_cast<std::size_t>(origin.getY())]
               [static_cast<std::size_t>(origin.getX())] = true;

        while (!frontier.empty()) {
            const Position current = frontier.front().first;
            const std::size_t distance = frontier.front().second;
            frontier.pop();
            m_cityGrid.setHazardous(current, true);

            if (distance >= age) {
                continue;
            }

            const Position neighbors[] = {
                Position(current.getX() + 1, current.getY()),
                Position(current.getX() - 1, current.getY()),
                Position(current.getX(), current.getY() + 1),
                Position(current.getX(), current.getY() - 1)
            };
            for (const Position& neighbor : neighbors) {
                if (!m_cityGrid.contains(neighbor) || !m_cityGrid.isTraversable(neighbor)) {
                    continue;
                }
                const std::size_t row = static_cast<std::size_t>(neighbor.getY());
                const std::size_t column = static_cast<std::size_t>(neighbor.getX());
                if (!visited[row][column]) {
                    visited[row][column] = true;
                    frontier.emplace(neighbor, distance + 1);
                }
            }
        }
    }
}

} // namespace rescuegrid
