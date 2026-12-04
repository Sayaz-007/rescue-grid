#include "rescuegrid/EvacuationPlanner.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace rescuegrid {
namespace {

struct FlowEdge {
    int to;
    std::size_t reverseIndex;
    std::size_t capacity;
    long long cost;
};

struct AssignmentLink {
    std::size_t shelterIndex;
    std::size_t edgeIndex;
    std::size_t initialCapacity;
    std::vector<Position> route;
};

void addEdge(std::vector<std::vector<FlowEdge>>& graph,
             int from,
             int to,
             std::size_t capacity,
             long long cost) {
    const std::size_t forwardIndex = graph[static_cast<std::size_t>(from)].size();
    const std::size_t reverseIndex = graph[static_cast<std::size_t>(to)].size();
    graph[static_cast<std::size_t>(from)].push_back(FlowEdge{to, reverseIndex, capacity, cost});
    graph[static_cast<std::size_t>(to)].push_back(FlowEdge{from, forwardIndex, 0, -cost});
}

} // namespace

EvacuationPlanner::EvacuationPlanner(const CityGrid& cityGrid)
    : m_cityGrid(cityGrid) {}

EvacuationPlan EvacuationPlanner::createPlan(
    const std::vector<EvacuationRequest>& requests,
    const std::vector<Shelter>& shelters) const {
    std::unordered_set<std::string> requestIds;
    for (const auto& request : requests) {
        if (request.id.empty() || request.evacueeCount == 0) {
            throw std::invalid_argument("Evacuation requests need an ID and at least one evacuee.");
        }
        if (!requestIds.insert(request.id).second) {
            throw std::invalid_argument("Evacuation request IDs must be unique.");
        }
    }

    std::unordered_set<std::string> shelterIds;
    for (const auto& shelter : shelters) {
        if (shelter.id.empty()) {
            throw std::invalid_argument("Shelters need a non-empty ID.");
        }
        if (!shelterIds.insert(shelter.id).second) {
            throw std::invalid_argument("Shelter IDs must be unique.");
        }
    }

    EvacuationPlan plan;
    if (requests.empty() || shelters.empty()) {
        for (const auto& request : requests) {
            plan.unassignedRequestIds.push_back(request.id);
            plan.unassignedEvacuees.push_back({request.id, request.evacueeCount});
        }
        return plan;
    }

    const RoutePlanner routePlanner(m_cityGrid);
    const int source = 0;
    const int requestBase = 1;
    const int shelterBase = requestBase + static_cast<int>(requests.size());
    const int sink = shelterBase + static_cast<int>(shelters.size());
    std::vector<std::vector<FlowEdge>> graph(static_cast<std::size_t>(sink + 1));
    std::vector<std::vector<AssignmentLink>> links(requests.size());

    for (std::size_t requestIndex = 0; requestIndex < requests.size(); ++requestIndex) {
        const int requestNode = requestBase + static_cast<int>(requestIndex);
        addEdge(graph, source, requestNode, requests[requestIndex].evacueeCount, 0);

        for (std::size_t shelterIndex = 0; shelterIndex < shelters.size(); ++shelterIndex) {
            std::vector<Position> route = routePlanner.findShortestPath(
                requests[requestIndex].origin, shelters[shelterIndex].location);
            if (route.empty() || shelters[shelterIndex].capacity == 0) {
                continue;
            }

            const std::size_t capacity = std::min(requests[requestIndex].evacueeCount,
                                                 shelters[shelterIndex].capacity);
            const std::size_t edgeIndex = graph[static_cast<std::size_t>(requestNode)].size();
            const long long distance = static_cast<long long>(route.size() - 1);
            addEdge(graph, requestNode,
                    shelterBase + static_cast<int>(shelterIndex), capacity, distance);
            links[requestIndex].push_back(
                AssignmentLink{shelterIndex, edgeIndex, capacity, std::move(route)});
        }
    }

    for (std::size_t shelterIndex = 0; shelterIndex < shelters.size(); ++shelterIndex) {
        addEdge(graph, shelterBase + static_cast<int>(shelterIndex), sink,
                shelters[shelterIndex].capacity, 0);
    }

    // Successive shortest augmenting paths maximize flow first and minimize
    // the total per-person route distance among maximum-flow plans.
    const long long infinity = std::numeric_limits<long long>::max();
    while (true) {
        std::vector<long long> distance(graph.size(), infinity);
        std::vector<int> previousNode(graph.size(), -1);
        std::vector<std::size_t> previousEdge(graph.size(), 0);
        distance[static_cast<std::size_t>(source)] = 0;

        for (std::size_t pass = 1; pass < graph.size(); ++pass) {
            bool changed = false;
            for (std::size_t node = 0; node < graph.size(); ++node) {
                if (distance[node] == infinity) {
                    continue;
                }
                for (std::size_t edgeIndex = 0; edgeIndex < graph[node].size(); ++edgeIndex) {
                    const FlowEdge& edge = graph[node][edgeIndex];
                    const std::size_t next = static_cast<std::size_t>(edge.to);
                    if (edge.capacity == 0 || distance[next] <= distance[node] + edge.cost) {
                        continue;
                    }
                    distance[next] = distance[node] + edge.cost;
                    previousNode[next] = static_cast<int>(node);
                    previousEdge[next] = edgeIndex;
                    changed = true;
                }
            }
            if (!changed) {
                break;
            }
        }

        if (previousNode[static_cast<std::size_t>(sink)] == -1) {
            break;
        }

        std::size_t flow = std::numeric_limits<std::size_t>::max();
        for (int node = sink; node != source;
             node = previousNode[static_cast<std::size_t>(node)]) {
            const int from = previousNode[static_cast<std::size_t>(node)];
            const FlowEdge& edge = graph[static_cast<std::size_t>(from)]
                                        [previousEdge[static_cast<std::size_t>(node)]];
            flow = std::min(flow, edge.capacity);
        }

        for (int node = sink; node != source;
             node = previousNode[static_cast<std::size_t>(node)]) {
            const int from = previousNode[static_cast<std::size_t>(node)];
            FlowEdge& edge = graph[static_cast<std::size_t>(from)]
                                  [previousEdge[static_cast<std::size_t>(node)]];
            edge.capacity -= flow;
            graph[static_cast<std::size_t>(node)][edge.reverseIndex].capacity += flow;
        }
    }

    for (std::size_t requestIndex = 0; requestIndex < requests.size(); ++requestIndex) {
        std::size_t assigned = 0;
        const int requestNode = requestBase + static_cast<int>(requestIndex);
        for (const AssignmentLink& link : links[requestIndex]) {
            const std::size_t remaining = graph[static_cast<std::size_t>(requestNode)]
                                                [link.edgeIndex].capacity;
            const std::size_t count = link.initialCapacity - remaining;
            if (count == 0) {
                continue;
            }
            assigned += count;
            plan.assignments.push_back(EvacuationAssignment{
                requests[requestIndex].id,
                shelters[link.shelterIndex].id,
                count,
                link.route
            });
        }
        plan.totalEvacueesAssigned += assigned;
        if (assigned < requests[requestIndex].evacueeCount) {
            const std::size_t unassigned = requests[requestIndex].evacueeCount - assigned;
            plan.unassignedRequestIds.push_back(requests[requestIndex].id);
            plan.unassignedEvacuees.push_back({requests[requestIndex].id, unassigned});
        }
    }

    return plan;
}

} // namespace rescuegrid
