#include "rescuegrid/CityGrid.h"

#include <cstddef>
#include <stdexcept>

namespace rescuegrid {

CityGrid::CityGrid(int width, int height)
    : m_width(width), m_height(height) {
    if (m_width <= 0 || m_height <= 0) {
        throw std::invalid_argument("City grid width and height must be positive.");
    }
    m_traversable.assign(static_cast<std::size_t>(m_height),
                         std::vector<bool>(static_cast<std::size_t>(m_width), true));
    m_hazardous.assign(static_cast<std::size_t>(m_height),
                       std::vector<bool>(static_cast<std::size_t>(m_width), false));
}

int CityGrid::getWidth() const {
    return m_width;
}

int CityGrid::getHeight() const {
    return m_height;
}

bool CityGrid::contains(const Position& position) const {
    return position.getX() >= 0 && position.getX() < m_width &&
           position.getY() >= 0 && position.getY() < m_height;
}

bool CityGrid::isTraversable(const Position& position) const {
    validatePosition(position);
    return m_traversable[static_cast<std::size_t>(position.getY())]
                        [static_cast<std::size_t>(position.getX())];
}

void CityGrid::setTraversable(const Position& position, bool traversable) {
    validatePosition(position);
    m_traversable[static_cast<std::size_t>(position.getY())]
                 [static_cast<std::size_t>(position.getX())] = traversable;
}

bool CityGrid::isHazardous(const Position& position) const {
    validatePosition(position);
    return m_hazardous[static_cast<std::size_t>(position.getY())]
                      [static_cast<std::size_t>(position.getX())];
}

void CityGrid::setHazardous(const Position& position, bool hazardous) {
    validatePosition(position);
    m_hazardous[static_cast<std::size_t>(position.getY())]
               [static_cast<std::size_t>(position.getX())] = hazardous;
}

void CityGrid::validatePosition(const Position& position) const {
    if (!contains(position)) {
        throw std::out_of_range("Position is outside the city grid.");
    }
}

} // namespace rescuegrid
