#ifndef RESCUEGRID_EVACUATIONPLANNER_H
#define RESCUEGRID_EVACUATIONPLANNER_H

#include "rescuegrid/RoutePlanner.h"

#include <cstddef>
#include <string>
#include <vector>

namespace rescuegrid {

struct EvacuationRequest {
    std::string id;
    Position origin;
    std::size_t evacueeCount;
};

struct Shelter {
    std::string id;
    Position location;
    std::size_t capacity;
};

struct EvacuationAssignment {
    std::string requestId;
    std::string shelterId;
    std::size_t evacueeCount;
    std::vector<Position> route;
};

struct UnassignedEvacuees {
    std::string requestId;
    std::size_t count;
};

struct EvacuationPlan {
    // A request may have more than one assignment if its group is split.
    std::vector<EvacuationAssignment> assignments;
    // IDs and counts here represent requests with at least one evacuee unassigned.
    std::vector<std::string> unassignedRequestIds;
    std::vector<UnassignedEvacuees> unassignedEvacuees;
    std::size_t totalEvacueesAssigned = 0;
};

/** Maximizes evacuated people, then minimizes total route distance. */
class EvacuationPlanner {
public:
    explicit EvacuationPlanner(const CityGrid& cityGrid);

    /**
     * @brief Builds a deterministic capacity-constrained minimum-cost evacuation plan.
     * @throws std::invalid_argument if IDs are empty or duplicated, or a request has no evacuees.
     */
    EvacuationPlan createPlan(const std::vector<EvacuationRequest>& requests,
                              const std::vector<Shelter>& shelters) const;

private:
    const CityGrid& m_cityGrid;
};

} // namespace rescuegrid

#endif // RESCUEGRID_EVACUATIONPLANNER_H
