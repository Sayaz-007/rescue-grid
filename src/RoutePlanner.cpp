#include "rescuegrid/RoutePlanner.h"

#include <array>
#include <queue>
#include <algorithm>

namespace rescuegrid {

RoutePlanner::RoutePlanner(const CityGrid& cityGrid)
    : m_cityGrid(cityGrid) {}

std::vector<Position> RoutePlanner::findShortestPath(const Position& start,
                                                     const Position& goal) const {
    const auto isSafe = [this](const Position& position) {
        return m_cityGrid.contains(position) &&
               m_cityGrid.isTraversable(position) &&
               !m_cityGrid.isHazardous(position);
    };

    if (!isSafe(start) || !isSafe(goal)) {
        return {};
    }
    if (start == goal) {
        return {start};
    }

    const int width = m_cityGrid.getWidth();
    const int height = m_cityGrid.getHeight();
    std::vector<std::vector<bool>> visited(
        static_cast<std::size_t>(height),
        std::vector<bool>(static_cast<std::size_t>(width), false));
    std::vector<std::vector<Position>> parent(
        static_cast<std::size_t>(height),
        std::vector<Position>(static_cast<std::size_t>(width), Position(-1, -1)));
    std::queue<Position> frontier;

    visited[static_cast<std::size_t>(start.getY())]
           [static_cast<std::size_t>(start.getX())] = true;
    frontier.push(start);

    const std::array<Position, 4> offsets = {
        Position(1, 0), Position(0, 1), Position(-1, 0), Position(0, -1)
    };

    while (!frontier.empty()) {
        const Position current = frontier.front();
        frontier.pop();
        if (current == goal) {
            break;
        }

        for (const Position& offset : offsets) {
            const Position neighbor(current.getX() + offset.getX(),
                                    current.getY() + offset.getY());
            if (!isSafe(neighbor)) {
                continue;
            }

            const std::size_t row = static_cast<std::size_t>(neighbor.getY());
            const std::size_t column = static_cast<std::size_t>(neighbor.getX());
            if (visited[row][column]) {
                continue;
            }

            visited[row][column] = true;
            parent[row][column] = current;
            frontier.push(neighbor);
        }
    }

    if (!visited[static_cast<std::size_t>(goal.getY())]
                [static_cast<std::size_t>(goal.getX())]) {
        return {};
    }

    std::vector<Position> path;
    Position current = goal;
    while (current != start) {
        path.push_back(current);
        current = parent[static_cast<std::size_t>(current.getY())]
                        [static_cast<std::size_t>(current.getX())];
    }
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    return path;
}

} // namespace rescuegrid
