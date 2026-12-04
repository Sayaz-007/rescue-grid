#ifndef RESCUEGRID_CITYGRID_H
#define RESCUEGRID_CITYGRID_H

#include "rescuegrid/Position.h"

#include <vector>

namespace rescuegrid {

/**
 * @brief Bounded row-and-column map of traversable city locations.
 *
 * Coordinates use the existing Position convention: x is the column and y
 * is the row. All locations start traversable and can be blocked or reopened.
 */
class CityGrid {
public:
    /** @throws std::invalid_argument if either dimension is not positive. */
    CityGrid(int width, int height);

    int getWidth() const;
    int getHeight() const;

    bool contains(const Position& position) const;
    bool isTraversable(const Position& position) const;
    void setTraversable(const Position& position, bool traversable);
    bool isHazardous(const Position& position) const;
    void setHazardous(const Position& position, bool hazardous);

private:
    void validatePosition(const Position& position) const;

    int m_width;
    int m_height;
    std::vector<std::vector<bool>> m_traversable;
    std::vector<std::vector<bool>> m_hazardous;
};

} // namespace rescuegrid

#endif // RESCUEGRID_CITYGRID_H
