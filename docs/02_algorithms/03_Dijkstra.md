# 03 — include/algorithms/Dijkstra.hpp

**Source file:** [include/algorithms/Dijkstra.hpp](../../include/algorithms/Dijkstra.hpp)
**Complexity:** O((V + E) log V) worst case
**Role:** Provides a baseline uninformed pathfinding algorithm. It is used in the routing engine to demonstrate the performance benefits of heuristic-guided search (A*) by running a direct comparison.

---

## Part 0 — Prerequisites: Dijkstra's Algorithm

### Uninformed Search

Dijkstra's algorithm finds the shortest path by expanding nodes in order of increasing distance from the source. It is *uninformed* or *unguided* — it expands in all directions equally, like a ripple spreading in a pond, because it has no sense of where the destination geographically lies.

### Why Implement It?

While A* is the primary algorithm used for routing, implementing Dijkstra provides a perfect baseline. By running both algorithms on the exact same graph and comparing the number of `nodesVisited`, we can quantify the massive search space reduction provided by the Haversine heuristic.

### Priority Queue as a Min-Heap

Just like A*, Dijkstra uses a **min-heap priority queue** (`std::greater<>`) to ensure that the node with the smallest accumulated distance (`dist`) is always expanded first.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include "Graph.hpp"
#include <vector>
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>
```
Standard includes. Notice we don't need `<functional>` here because there is no pluggable heuristic function.

```cpp
namespace algorithms {

struct DijkstraResult {
    std::vector<int> path;
    int nodesVisited = 0;
};
```
**User-defined struct.** Identical to `AStarResult` to keep the API consistent.
- `path` — sequence of dense node IDs.
- `nodesVisited` — tracks how many nodes were popped from the queue.

```cpp
inline DijkstraResult dijkstra(
    const Graph<int, double>& graph,
    int src,
    int dst
)
```
**User-defined function.** It takes the graph, source, and destination. There is no `heuristic` parameter.

```cpp
    DijkstraResult result;
    if (!graph.hasNode(src) || !graph.hasNode(dst)) {
        return result; // Empty path
    }
```
**Early exit guard.** If either node is missing, return an empty path.

```cpp
    using PQueueElement = std::pair<double, int>;
    std::priority_queue<PQueueElement, std::vector<PQueueElement>, std::greater<PQueueElement>> pq;

    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> came_from;
```
**Data structure initialization:**
- `PQueueElement` holds `{distance, node_id}`.
- `dist` replaces `g_score` from A*, tracking the exact shortest distance from the source to each node.
- `came_from` tracks the path backwards.

```cpp
    dist[src] = 0.0;
    pq.push({0.0, src});
```
Initialize the source node with distance `0.0` and push it to the queue.

```cpp
    while (!pq.empty()) {
        auto [current_dist, current] = pq.top();
        pq.pop();
```
The main loop. We pop the node with the absolute shortest distance from the source.

```cpp
        if (current_dist > dist[current]) {
            continue;
        }
```
**Stale entry check.** Same lazy-deletion optimization as A*. If we previously found a better path to this node, this queue entry is outdated.

```cpp
        result.nodesVisited++;

        if (current == dst) {
            int curr = dst;
            while (curr != src) {
                result.path.push_back(curr);
                curr = came_from[curr];
            }
            result.path.push_back(src);
            std::reverse(result.path.begin(), result.path.end());
            return result;
        }
```
**Goal reached!** We reconstruct the path using the `came_from` map, just as in A*.

```cpp
        for (const auto& edge : graph.neighbors(current)) {
            int neighbor = edge.to;
            double new_dist = dist[current] + edge.weight;
            
            if (dist.find(neighbor) == dist.end() || new_dist < dist[neighbor]) {
                came_from[neighbor] = current;
                dist[neighbor] = new_dist;
                pq.push({new_dist, neighbor});
            }
        }
    }
    return result;
}
} // namespace algorithms
```
**Relaxation step.** If the new path to the neighbor is cheaper than any previously known path, we update `dist`, `came_from`, and push to the queue.

---

## Part 2 — Comparison with A* Structure

If you look closely at `AStar.hpp` and `Dijkstra.hpp`, they are nearly identical. 

The **only** structural difference is in the queue pushing logic:
- **Dijkstra:** `pq.push({new_dist, neighbor});`
- **A\*:** `pq.push({new_dist + heuristic(neighbor, dst), neighbor});`

This tiny addition of `+ heuristic(...)` is what transforms a "blind" search into an "intelligent" search.

---

## Key Takeaways

| Concept | Detail |
|---|---|
| Uninformed Search | Explores uniformly; no concept of where the destination is. |
| Lazy Deletion | Re-uses the `current_dist > dist[current]` trick to skip stale entries. |
| Baseline Metric | Essential for proving the value of the A* heuristic in real-world benchmarks. |
| A* Degeneration | If `h(n) = 0` in A*, it perfectly mimics this Dijkstra implementation. |
