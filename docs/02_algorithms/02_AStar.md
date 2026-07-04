# 02 — include/algorithms/AStar.hpp

**Source file:** [include/algorithms/AStar.hpp](../../include/algorithms/AStar.hpp)
**Complexity:** O((V + E) log V) worst case — in practice much faster with a good heuristic
**Role:** The pathfinding brain of the routing engine. Finds the optimal shortest path between two nodes using the A* algorithm, guided by a pluggable heuristic function.

---

## Part 0 — Prerequisites: The A* Algorithm

### Why Not Dijkstra?

Dijkstra's algorithm finds the shortest path by expanding nodes in order of increasing distance from the source. It is *unguided* — it expands in all directions equally.

A* improves on Dijkstra by using a **heuristic** — an estimate of how far each node is from the goal. Nodes that are "closer to the goal" are prioritised, dramatically reducing the number of nodes explored.

### f(n) = g(n) + h(n)

The core formula of A*:
- **`g(n)`** — the actual cost paid to reach node `n` from the source (exact, computed during search)
- **`h(n)`** — the *estimated* cost from node `n` to the destination (heuristic, approximate)
- **`f(n)`** — the total estimated cost of the cheapest path through `n`

The priority queue always expands the node with the **smallest `f(n)` first**.

### Priority Queue as a Min-Heap

`std::priority_queue` by default is a **max-heap** (largest element at top). We want a **min-heap** (smallest f-score at top), so we pass `std::greater<>` as the comparator:

```cpp
std::priority_queue<pair<double,int>, vector<pair<double,int>>, std::greater<>>
//                  ^element type     ^container                 ^comparator = min-heap
```

### The Stale Entry Optimization

When we find a cheaper path to a node, we push a *new* entry into the priority queue rather than updating the old one (updating in-place would require a Fibonacci heap). This means old, suboptimal entries linger in the queue. We skip them by checking if the f-score we popped is outdated.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include "Graph.hpp"
#include <vector>
#include <queue>
#include <unordered_map>
#include <functional>
#include <limits>
#include <algorithm>
```
`<queue>` provides `std::priority_queue`. `<functional>` provides `std::function`. `<algorithm>` provides `std::reverse`.

```cpp
namespace algorithms {
```
**User-defined namespace.** `astar` is a generic algorithm, kept in `algorithms::` to distinguish it from the `osm::` domain code.

```cpp
struct AStarResult {
    std::vector<int> path;
    int nodesVisited = 0;
};
```
**User-defined struct.** The return type of `astar`:
- `path` — the sequence of dense node IDs from source to destination (in order). Empty if no path exists.
- `nodesVisited` — counts how many nodes were popped from the priority queue. This metric shows how much of the graph A* explored; compare to `graph.nodeCount()` to understand efficiency.

```cpp
inline AStarResult astar(
    const Graph<int, double>& graph,
    int src,
    int dst,
    std::function<double(int, int)> heuristic
)
```
**User-defined function.** `inline` keeps the definition in the header (no separate `.cpp` needed). Parameters:
- `graph` — the road network graph (passed by `const&` to avoid copying)
- `src`, `dst` — dense node IDs (not OSM IDs — IDMapper converts before calling)
- `heuristic` — a **`std::function`** (built-in type-erased callable wrapper) that accepts two node IDs and returns a `double` cost estimate. In practice, this is the Haversine lambda from `main_routing.cpp`.

```cpp
    AStarResult result;
    if (!graph.hasNode(src) || !graph.hasNode(dst)) {
        return result; // Empty path
    }
```
**Early exit.** If either node doesn't exist in the graph, return an empty `AStarResult` immediately rather than crashing.

```cpp
    using PQueueElement = std::pair<double, int>;
    std::priority_queue<PQueueElement, std::vector<PQueueElement>, std::greater<PQueueElement>> pq;
```
**`using` alias** (built-in C++11 syntax) — `PQueueElement` is a type alias for `std::pair<double, int>`, representing `{f_score, node_id}`. The `std::greater<PQueueElement>` comparator makes this a min-heap: the pair with the **smallest first element** (smallest f-score) is returned by `pq.top()`.

```cpp
    std::unordered_map<int, double> g_score;
    std::unordered_map<int, int> came_from;
    g_score[src] = 0.0;
    pq.push({heuristic(src, dst), src});
```
**Data structure initialization:**
- `g_score` — maps each visited node to its best known cost from the source.
- `came_from` — maps each visited node to the node we came from to reach it (for path reconstruction).
- The source node gets `g_score = 0` and is added to the queue with `f = h(src, dst)` (since `g(src) = 0`).

```cpp
    while (!pq.empty()) {
        auto [current_f, current] = pq.top();
        pq.pop();
```
The main A* loop. **`auto [current_f, current]`** is a C++17 **structured binding** — it unpacks the `std::pair` into two named variables in one line. `pq.top()` returns the element with the smallest f-score (built-in method); `pq.pop()` removes it.

```cpp
        if (current_f > g_score[current] + heuristic(current, dst)) {
            continue;
        }
```
**Stale entry check.** If the f-score we just popped is larger than what we would compute fresh (`g_score[current] + h(current, dst)`), this entry is outdated — we've already processed this node via a cheaper path. Skip it.

```cpp
        result.nodesVisited++;
        if (current == dst) {
            // Path found! Reconstruct backwards.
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
If we've reached the destination, we **trace back** through `came_from` from `dst` to `src`, building the path in reverse. `std::reverse` (built-in `<algorithm>` function) flips the vector to give us source→destination order.

```cpp
        for (const auto& edge : graph.neighbors(current)) {
            int neighbor = edge.to;
            double tentative_g = g_score[current] + edge.weight;
            if (g_score.find(neighbor) == g_score.end() || tentative_g < g_score[neighbor]) {
                came_from[neighbor] = current;
                g_score[neighbor] = tentative_g;
                double f = tentative_g + heuristic(neighbor, dst);
                pq.push({f, neighbor});
            }
        }
```
**Relaxation step.** For each neighbor, compute the cost to reach it via `current` (`tentative_g`). If this is cheaper than any previously known path, update `came_from` and `g_score`, and push the new entry to the priority queue.

---

## Part 2 — Worked Example: A* Trace on sample.osm (1001 → 1008)

Dense IDs: 1001→0, 1002→1, 1003→2, 1004→3, 1005→4, 1006→5, 1007→6, 1008→7

```text
Start: src=0, dst=7
g_score={0:0}, pq=[(h(0,7)≈0.575, node:0)]

Pop (0.575, 0):
  nodesVisited=1
  Neighbors of 0: [1 (w=0.086), ...]
  g(0→1) = 0 + 0.086 = 0.086; f(1) = 0.086 + h(1,7)
  Push (f(1), 1) into pq

Pop (f(1), 1):
  nodesVisited=2
  ... continues expanding toward dst...

Pop (f(7), 7):
  current == dst → PATH FOUND!
  Trace: 7←6←5←4←3←2←1←0
  Reverse: [0,1,2,3,4,5,6,7]
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `f(n) = g(n) + h(n)` | Balances actual cost (exact) with estimated remaining cost (heuristic) |
| Min-heap with `std::greater` | Always expands the most promising node first |
| Stale entry skip | Avoids the overhead of a Fibonacci heap by checking freshness |
| `came_from` map | Enables O(path length) path reconstruction after reaching destination |
| `std::function` heuristic | Decouples the algorithm from the specific heuristic — works with any lambda |
| Empty path return | Gracefully handles unreachable destinations without crashing |
