#pragma once

#include "Graph.hpp"
#include <vector>
#include <queue>
#include <unordered_map>
#include <functional>
#include <limits>
#include <algorithm>

namespace algorithms {

/**
 * @brief Result of an A* pathfinding query.
 */
struct AStarResult {
    std::vector<int> path;       // Ordered list of node IDs from source to destination
    int nodesVisited = 0;        // Number of nodes popped from priority queue (for profiling)
};

/**
 * @brief A* Pathfinding Algorithm on a Graph.
 *
 * Finds the shortest path between `src` and `dst` using the provided heuristic function.
 * 
 * @param graph The generic Graph reference.
 * @param src The source node ID.
 * @param dst The destination node ID.
 * @param heuristic A lambda returning the estimated cost from node u to dst.
 * @return AStarResult containing the path and nodes visited.
 */
inline AStarResult astar(
    const Graph<int, double>& graph,
    int src,
    int dst,
    std::function<double(int, int)> heuristic
) {
    AStarResult result;
    
    if (!graph.hasNode(src) || !graph.hasNode(dst)) {
        return result; // Empty path
    }
    
    // Priority queue stores {f_score, node_id}
    // We want the smallest f_score at the top, so we use greater.
    using PQueueElement = std::pair<double, int>;
    std::priority_queue<PQueueElement, std::vector<PQueueElement>, std::greater<PQueueElement>> pq;
    
    std::unordered_map<int, double> g_score;
    std::unordered_map<int, int> came_from;
    
    // Initialize starting node
    g_score[src] = 0.0;
    pq.push({heuristic(src, dst), src});
    
    while (!pq.empty()) {
        auto [current_f, current] = pq.top();
        pq.pop();
        
        // Skip stale queue entries: if we already found a better path to current,
        // it means we pushed it multiple times but popped the better one first.
        if (current_f > g_score[current] + heuristic(current, dst)) {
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
            double tentative_g = g_score[current] + edge.weight;
            
            // If neighbor not seen yet, or we found a cheaper path to it
            if (g_score.find(neighbor) == g_score.end() || tentative_g < g_score[neighbor]) {
                came_from[neighbor] = current;
                g_score[neighbor] = tentative_g;
                double f = tentative_g + heuristic(neighbor, dst);
                pq.push({f, neighbor});
            }
        }
    }
    
    // Queue empty, no path exists
    return result;
}

} // namespace algorithms
