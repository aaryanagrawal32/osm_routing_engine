# 06 — A* Pathfinding Algorithm

> **Context for this project:** A\* is the algorithm that finds the **shortest path** between two points on your road graph. It is implemented in `include/algorithms/AStar.hpp`. This document explains it from first principles (BFS → Dijkstra → A\*) and then walks through your code in detail.

---

## Table of Contents

1. [The Problem — What Are We Solving?](#1-the-problem--what-are-we-solving)
2. [BFS — The Simplest Graph Search](#2-bfs--the-simplest-graph-search)
3. [Dijkstra's Algorithm — Adding Weights](#3-dijkstras-algorithm--adding-weights)
4. [A\* — Adding Intelligence](#4-a--adding-intelligence)
   - 4.1 [The f = g + h Formula](#41-the-f--g--h-formula)
   - 4.2 [The Heuristic Function](#42-the-heuristic-function)
   - 4.3 [Admissibility — Why It Matters](#43-admissibility--why-it-matters)
5. [Priority Queue (Min-Heap) — The Core Data Structure](#5-priority-queue-min-heap--the-core-data-structure)
6. [Your `AStar.hpp` — Complete Line-by-Line Walkthrough](#6-your-astarhpp--complete-line-by-line-walkthrough)
7. [The Stale Entry Trick — Lazy Deletion](#7-the-stale-entry-trick--lazy-deletion)
8. [Path Reconstruction — `came_from` Map](#8-path-reconstruction--came_from-map)
9. [A\* in Action — Step-by-Step Trace](#9-a-in-action--step-by-step-trace)
10. [Time and Space Complexity](#10-time-and-space-complexity)
11. [Quick Reference Cheat Sheet](#11-quick-reference-cheat-sheet)

---

## 1. The Problem — What Are We Solving?

Given:
- A weighted directed graph (your road network)
- A source node `src` (start location)
- A destination node `dst` (end location)

Find: The **minimum-cost path** (shortest distance in km) from `src` to `dst`.

This is called the **Single-Source Single-Destination Shortest Path** problem.

---

## 2. BFS — The Simplest Graph Search

**Breadth-First Search (BFS)** explores nodes level by level (by number of hops):

```
Queue: [src]
Visit src → add neighbors → Queue: [A, B]
Visit A   → add neighbors → Queue: [B, C, D]
Visit B   → add neighbors → Queue: [C, D, E]
...until dst is found
```

**Problem:** BFS treats all edges as equal weight (cost = 1 hop). For road routing where edges have different distances, BFS might find the path with fewest turns but not the shortest distance.

---

## 3. Dijkstra's Algorithm — Adding Weights

**Dijkstra's algorithm** always processes the node with the **smallest known total distance** from `src` first.

```
g_score[node] = shortest known distance from src to node

Priority Queue (min-heap): always pop the node with smallest g_score

Algorithm:
1. g_score[src] = 0; push (0, src) to priority queue
2. Pop (cost, current) from queue
3. If current == dst: done!
4. For each neighbor of current:
     new_cost = g_score[current] + edge_weight
     if new_cost < g_score[neighbor]:
         g_score[neighbor] = new_cost
         push (new_cost, neighbor) to queue
```

**Limitation:** Dijkstra explores in all directions equally — even away from the destination. For a city with 500K nodes, it might explore 400K nodes before finding the destination.

---

## 4. A\* — Adding Intelligence

A\* improves Dijkstra by adding a **heuristic** — an estimate of how far each node is from the destination. Instead of just minimizing `g` (cost so far), A\* minimizes `f = g + h`.

### 4.1 The f = g + h Formula

For each node `n`:
```
f(n) = g(n) + h(n)

where:
  g(n) = exact cost from src to n (known, computed so far)
  h(n) = estimated cost from n to dst (the heuristic — an educated guess)
  f(n) = estimated total path cost through n
```

A\* always expands the node with the **smallest f value** — i.e., the node that seems most likely to be on the optimal path.

### 4.2 The Heuristic Function

In your project:
```cpp
[&nodes](int u, int v) {
    return haversine::distance(nodes[u], nodes[v]);
}
```

`h(n) = haversine(n, dst)` = straight-line distance from node `n` to destination.

**Why this is smart:** A\* doesn't waste time exploring nodes in the opposite direction from the destination. If `dst` is North, nodes to the South will have high `h` values and get explored last (or never, if a path is found first).

### 4.3 Admissibility — Why It Matters

For A\* to guarantee the **optimal** path, `h` must never overestimate:
```
h(n) ≤ actual_distance(n, dst)   for all n
```

Haversine = straight-line distance ≤ road distance (roads always detour). ✓ Admissible.

If `h` overestimates → A\* might skip the true shortest path → suboptimal result.
If `h = 0` → A\* degenerates into Dijkstra (still correct, but slower).
If `h` = perfect estimate → A\* explores only nodes on the optimal path (maximum efficiency).

---

## 5. Priority Queue (Min-Heap) — The Core Data Structure

A\* uses a **min-heap priority queue** — a data structure that efficiently gives you the element with the smallest value.

```cpp
using PQueueElement = std::pair<double, int>;   // {f_score, node_id}

std::priority_queue<
    PQueueElement,            // Element type
    std::vector<PQueueElement>,  // Container
    std::greater<PQueueElement>  // Comparator: smallest f on top
> pq;
```

**`std::priority_queue` default:** max-heap (largest on top). `std::greater` reverses this → min-heap (smallest on top).

**Why pairs `{f_score, node_id}`?** `std::pair` comparisons check the first element first. So pairs are sorted by `f_score`, breaking ties with `node_id`.

**Operations:**
- `pq.push({f, node})` — insert: O(log N)
- `pq.top()` — peek at minimum: O(1)
- `pq.pop()` — remove minimum: O(log N)

---

## 6. Your `AStar.hpp` — Complete Line-by-Line Walkthrough

```cpp
inline AStarResult astar(
    const Graph<int, double>& graph,
    int src,
    int dst,
    std::function<double(int, int)> heuristic
) {
```
- `const Graph<int, double>&` — read-only reference to the graph (no copy)
- `std::function<double(int,int)>` — accepts any callable (lambda, function pointer, functor) that takes two ints and returns a double. This makes A\* generic — the heuristic is plugged in from outside.

```cpp
    AStarResult result;

    if (!graph.hasNode(src) || !graph.hasNode(dst)) {
        return result; // Empty path — src or dst not in graph
    }
```
Early exit guard. If you pass a node ID that's not in the graph (e.g. a disconnected node like 9999 from sample.osm), return empty result immediately.

```cpp
    using PQueueElement = std::pair<double, int>;
    std::priority_queue<PQueueElement,
                        std::vector<PQueueElement>,
                        std::greater<PQueueElement>> pq;

    std::unordered_map<int, double> g_score;
    std::unordered_map<int, int>    came_from;
```
- `g_score`: maps each visited node to its best known distance from `src`
- `came_from`: maps each node to its predecessor on the current best path (used for reconstruction)

```cpp
    g_score[src] = 0.0;
    pq.push({heuristic(src, dst), src});
```
Initialize: source node has g=0. Push with f = h(src, dst) (since g=0, f=h).

```cpp
    while (!pq.empty()) {
        auto [current_f, current] = pq.top();
        pq.pop();
```
C++17 structured bindings: `auto [a, b] = pair` unpacks the pair into two variables. `current_f` = the f-score this entry was pushed with. `current` = node ID.

```cpp
        if (current_f > g_score[current] + heuristic(current, dst)) {
            continue;
        }
```
**Stale entry check.** See Section 7 for a detailed explanation.

```cpp
        result.nodesVisited++;

        if (current == dst) {
            // Reconstruct path backwards using came_from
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
**Goal reached!** Walk back through `came_from` from `dst` to `src` — this builds the path in reverse. `std::reverse` fixes the order.

```cpp
        for (const auto& edge : graph.neighbors(current)) {
            int    neighbor    = edge.to;
            double tentative_g = g_score[current] + edge.weight;

            if (g_score.find(neighbor) == g_score.end()
                || tentative_g < g_score[neighbor]) {

                came_from[neighbor] = current;
                g_score[neighbor]   = tentative_g;
                double f = tentative_g + heuristic(neighbor, dst);
                pq.push({f, neighbor});
            }
        }
    }

    return result;   // Queue empty → no path exists (disconnected graph)
}
```

The neighbor relaxation loop:
- Compute tentative new g-score via this edge
- If it's better than what we had → update `g_score` and `came_from`, push to queue

---

## 7. The Stale Entry Trick — Lazy Deletion

A\* uses a priority queue, but `std::priority_queue` in C++ does **not support update/decrease-key operations** efficiently. Instead, when we find a better path to a node, we **push a new entry** rather than updating the old one.

This means the queue can have **multiple entries for the same node**:
```
Queue might contain:
  (2.5, node_5)   ← old entry (pushed when we thought g=2.5)
  (1.8, node_5)   ← new entry (pushed when we found g=1.8)
```

When we pop `(1.8, node_5)` and process it (updating neighbors), we later pop `(2.5, node_5)`. At this point, we know `g_score[node_5] = 1.8` — the f-value stored in the queue entry (`2.5`) is higher than the current best f. This entry is **stale** and can be skipped.

**Your stale check:**
```cpp
if (current_f > g_score[current] + heuristic(current, dst)) {
    continue;   // Stale entry — we already found a better path to this node
}
```

This recomputes what the f-value *should* be for the current best g-score and compares it to the stored f-value. If the stored f is higher, this entry is outdated → skip it.

**Why this works:** Since A\* processes nodes in order of f-score, the first time a node is popped from the queue, it is popped with the optimal f-score. Any subsequent pops of the same node will have higher f-scores → stale → skipped.

---

## 8. Path Reconstruction — `came_from` Map

`came_from[v] = u` means "on the optimal path to v, we came from u."

**Building the path backwards:**
```
dst = 7
came_from[7] = 6
came_from[6] = 5
came_from[5] = 4
came_from[4] = 3
came_from[3] = 2
came_from[2] = 1
came_from[1] = 0   = src

Trace: 7 → 6 → 5 → 4 → 3 → 2 → 1 → 0
After reverse: [0, 1, 2, 3, 4, 5, 6, 7]  ← the path!
```

The `while (curr != src)` loop terminates because we initialized with `src` and `came_from` always leads toward it.

---

## 9. A\* in Action — Step-by-Step Trace

Using `sample.osm` graph, finding path from node 0 to node 7:

```
Initial: g_score[0]=0, pq=[(h(0,7), 0)]

Step 1: Pop (h(0,7), 0). Expand node 0.
  Neighbor 1: tentative_g = 0 + 0.087 = 0.087
  Push (0.087 + h(1,7), 1) to pq.
  g_score[1]=0.087, came_from[1]=0

Step 2: Pop (..., 1). Expand node 1.
  Neighbor 0: tentative_g=0.174 > g_score[0]=0 → skip
  Neighbor 2: tentative_g=0.087+0.087=0.174
  g_score[2]=0.174, came_from[2]=1

Step 3: Pop (..., 2). Expand node 2.
  Neighbor 1: worse → skip
  Neighbor 3: tentative_g=0.174+0.078=0.252
  g_score[3]=0.252, came_from[3]=2

...continuing similarly through 3→4→5→6→7...

When node 7 is popped:
  path = [7], curr=came_from[7]=6
  path = [7,6], curr=5
  ...
  path = [7,6,5,4,3,2,1,0]
  After reverse: [0,1,2,3,4,5,6,7] ✓
  Total distance: 7 × 0.087 ≈ 0.56 km (approx)
```

---

## 10. Time and Space Complexity

| Algorithm | Time | Space | Notes |
|-----------|------|-------|-------|
| BFS | O(V + E) | O(V) | Unweighted only |
| Dijkstra | O((V + E) log V) | O(V) | No heuristic |
| A\* (worst) | O((V + E) log V) | O(V) | Degenerates to Dijkstra if h=0 |
| A\* (best) | O(E) along optimal path | O(path length) | Perfect heuristic |

V = number of nodes, E = number of edges.

In practice for road networks, A\* with Haversine heuristic typically visits **5-20×** fewer nodes than Dijkstra for long-distance queries — a significant speedup.

---

## 11. Quick Reference Cheat Sheet

```
A* KEY CONCEPTS
─────────────────────────────────────────────────────────────────
f(n) = g(n) + h(n)
  g(n) = cost from src to n (exact, computed)
  h(n) = estimate from n to dst (heuristic, Haversine)
  f(n) = estimated total path cost through n
─────────────────────────────────────────────────────────────────
Min-heap priority queue → always expand node with smallest f
─────────────────────────────────────────────────────────────────
Stale entry skip: if current_f > g_score[curr] + h(curr,dst) → skip
─────────────────────────────────────────────────────────────────
Path reconstruction: trace came_from[dst] back to src, then reverse
─────────────────────────────────────────────────────────────────
Admissible heuristic h(n) ≤ true_cost(n,dst) → optimal path guaranteed
─────────────────────────────────────────────────────────────────
YOUR CODE VARIABLES
g_score[node]   = best known distance from src to node
came_from[node] = predecessor on the best known path
pq              = min-heap of {f_score, node_id} pairs
nodesVisited    = profiling counter (nodes actually expanded)
─────────────────────────────────────────────────────────────────
```

---

*Previous: [05 — Haversine Formula](./05_haversine_formula.md)*
*Next: [07 — Full Pipeline Walkthrough](./07_full_pipeline.md)*
