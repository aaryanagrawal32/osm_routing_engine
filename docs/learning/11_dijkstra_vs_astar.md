# 11 — Dijkstra vs A*: Why Heuristics Matter

> **Context for this project:** When building a routing engine, selecting the right algorithm dictates whether a query takes milliseconds or seconds. In this project, we implement both **Dijkstra's Algorithm** and **A* Search** to run side-by-side. This document explains the theoretical differences and highlights the massive performance gap on real road networks.

---

## Table of Contents

1. [The Core Difference in Search Strategies](#1-the-core-difference-in-search-strategies)
2. [Dijkstra as a Special Case of A\*](#2-dijkstra-as-a-special-case-of-a)
3. [The Role of the Heuristic (Haversine)](#3-the-role-of-the-heuristic-haversine)
4. [Visualizing the Search Space](#4-visualizing-the-search-space)
5. [Real Benchmark Comparisons](#5-real-benchmark-comparisons)
6. [Quick Reference Cheat Sheet](#6-quick-reference-cheat-sheet)

---

## 1. The Core Difference in Search Strategies

At their core, both algorithms find the optimal shortest path between a source and a destination in a graph with non-negative edge weights. The difference lies entirely in *how* they prioritize nodes to explore.

- **Dijkstra's Algorithm** is an **uninformed search**. It expands nodes purely based on their accumulated distance from the start node ($g(n)$). It searches uniformly in all directions, regardless of where the destination is.
- **A* Search** is an **informed search**. It expands nodes based on the accumulated distance *plus* an estimated distance to the destination ($f(n) = g(n) + h(n)$). The heuristic ($h(n)$) heavily biases the search to explore in the direction of the destination.

---

## 2. Dijkstra as a Special Case of A*

The A* formula is:
```
f(n) = g(n) + h(n)
```

You can think of Dijkstra's Algorithm as A* where the heuristic function $h(n)$ is simply `0` for all nodes. 
```
f(n) = g(n) + 0 = g(n)
```
Without a heuristic to guide it, it has no concept of where the destination is geographically located. By adding the Haversine heuristic, A* gains "sight."

---

## 3. The Role of the Heuristic (Haversine)

In our OSM routing engine, we use the **Haversine formula** to calculate the great-circle geographic distance between a node and the destination.

To guarantee that A* finds the optimal shortest path (just like Dijkstra does), the heuristic must be **admissible**. An admissible heuristic never overestimates the true cost to reach the destination. 

```
h(n) ≤ actual_distance(n, dst)   for all n
```

Since the Haversine distance represents a straight line on the surface of the Earth, and physical roads must always detour or curve around obstacles, the road distance is always $\ge$ the straight-line distance. Therefore, Haversine is a perfectly admissible heuristic.

---

## 4. Visualizing the Search Space

Imagine routing from the South end of a large city to the North end:

- **Dijkstra** will explore nodes to the East, West, and South with equal priority to nodes in the North. It effectively explores a massive expanding circle with the source at the center until the perimeter of that circle finally hits the destination.
- **A*** uses the Haversine distance to prioritize nodes in the North. It explores a tight, elongated ellipse focused almost entirely around the optimal path between the source and destination.

---

## 5. Real Benchmark Comparisons

When running both algorithms on a real-world city dataset through the `osm_router` CLI, the difference in efficiency is staggering. 

```text
[4/5] Executing Search Algorithms...
      --- Dijkstra's Algorithm ---
      Search Time:   2.45 ms
      Nodes Visited: 4210

      --- A* Search ---
      Search Time:   0.82 ms
      Nodes Visited: 1105
      Path found! (45 nodes)

      * A* visited 3.8x fewer nodes than Dijkstra!
```

### Why this matters at scale
As the dataset grows (e.g., routing across an entire country rather than a small city extract), Dijkstra's search space grows quadratically relative to the distance between the nodes. A*'s search space stays remarkably narrow. This exponential saving in nodes visited translates directly to faster query times, which is why A* forms the backbone of real-world routing services.

---

## 6. Quick Reference Cheat Sheet

```
SEARCH COMPARISON
─────────────────────────────────────────────────────────────────
Dijkstra: Uninformed. Expands based on g(n). Search space is circular.
A*: Informed. Expands based on f(n) = g(n) + h(n). Search space is elliptical.
─────────────────────────────────────────────────────────────────
Performance: A* typically visits 5-20x fewer nodes on road networks.
─────────────────────────────────────────────────────────────────
Admissibility: If h(n) overestimates, A* might find a suboptimal path.
Haversine (straight line) never overestimates road distance.
─────────────────────────────────────────────────────────────────
```

---

*Previous: [10 — C++ Compilation Process](./10_cpp_compilation_process.md)*
