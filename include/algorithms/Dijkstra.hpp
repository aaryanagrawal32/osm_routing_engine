#pragma once

#include "Graph.hpp"
#include <vector>
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include <functional>

namespace algorithms {

/**
 * @brief Result of a Dijkstra pathfinding query.
 */
struct DijkstraResult {
    std::vector<int> path;       // Ordered list of node IDs from source to destination
    int nodesVisited = 0;        // Number of nodes popped from priority queue (for profiling)
};

/**
 * @brief Dijkstra Pathfinding Algorithm on a Graph.
 *
 * Finds the shortest path between `src` and `dst` without using any heuristic.
 * 
 * @param graph The generic Graph reference.
 * @param src The source node ID.
 * @param dst The destination node ID.
 * @return DijkstraResult containing the path and nodes visited.
 */
inline DijkstraResult dijkstra(
    const Graph<int, double>& graph,
    int src,
    int dst
) {
    DijkstraResult result;
    
    if (!graph.hasNode(src) || !graph.hasNode(dst)) {
        return result; // Empty path
    }
    
    // Priority queue stores {distance, node_id}
    // We want the smallest distance at the top, so we use greater.
    using PQueueElement = std::pair<double, int>;
    std::priority_queue<PQueueElement, std::vector<PQueueElement>, std::greater<PQueueElement>> pq;
    
    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> came_from;
    
    // Initialize starting node
    dist[src] = 0.0;
    pq.push({0.0, src});
    
    while (!pq.empty()) {
        auto [current_dist, current] = pq.top();
        pq.pop();
        
        // Skip stale queue entries
        if (current_dist > dist[current]) {
            continue;
        }
        
        result.nodesVisited++;
        
        if (current == dst) {
            // Path found! Reconstruct path backwards.
            int curr = dst;
            while (curr != src) {
                result.path.push_back(curr);
                curr = came_from[curr];
            }
            result.path.push_back(src);
            std::reverse(result.path.begin(), result.path.end());
            return result;
        }
        
        for (const auto& edge : graph.neighbors(current)) {
            int neighbor = edge.to;
            double new_dist = dist[current] + edge.weight;
            
            // If neighbor not seen yet, or we found a cheaper path to it
            if (dist.find(neighbor) == dist.end() || new_dist < dist[neighbor]) {
                came_from[neighbor] = current;
                dist[neighbor] = new_dist;
                pq.push({new_dist, neighbor});
            }
        }
    }
    
    // Queue empty, no path exists
    return result;
}

} // namespace algorithms
