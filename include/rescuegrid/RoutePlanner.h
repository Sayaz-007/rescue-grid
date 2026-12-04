#ifndef RESCUEGRID_ROUTEPLANNER_H
#define RESCUEGRID_ROUTEPLANNER_H

#include "rescuegrid/CityGrid.h"

#include <vector>

namespace rescuegrid {

/** Finds minimum-step routes that avoid blocked and hazardous cells. */
class RoutePlanner {
public:
    explicit RoutePlanner(const CityGrid& cityGrid);

    /**
     * @brief Returns a shortest four-direction path including both endpoints.
     * @return Empty when an endpoint is invalid/unsafe or no route exists.
     */
    std::vector<Position> findShortestPath(const Position& start,
                                           const Position& goal) const;

private:
    const CityGrid& m_cityGrid;
};

} // namespace rescuegrid

#endif // RESCUEGRID_ROUTEPLANNER_H
