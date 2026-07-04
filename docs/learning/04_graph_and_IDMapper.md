# 04 — Graphs, Adjacency Lists & ID Compression

> **Context for this project:** The road network from OSM is modeled as a **weighted directed graph**. This document explains what graphs are, how your `Graph<int, double>` template stores them, and why the `IDMapper` class is needed to bridge OSM's massive IDs and efficient array storage.

---

## Table of Contents

1. [What is a Graph?](#1-what-is-a-graph)
2. [Graph Terminology](#2-graph-terminology)
3. [Ways to Store a Graph](#3-ways-to-store-a-graph)
   - 3.1 [Adjacency Matrix](#31-adjacency-matrix)
   - 3.2 [Adjacency List](#32-adjacency-list-your-choice)
4. [Your `Graph<NodeType, WeightType>` Template](#4-your-graphnodetype-weighttype-template)
   - 4.1 [The `Edge` struct](#41-the-edge-struct)
   - 4.2 [Core Methods Explained](#42-core-methods-explained)
5. [The ID Compression Problem](#5-the-id-compression-problem)
6. [Your `IDMapper` Class — Complete Walkthrough](#6-your-idmapper-class--complete-walkthrough)
7. [How Graph + IDMapper + GeoNode Work Together](#7-how-graph--idmapper--geonode-work-together)
8. [Road Network as a Graph — Concrete Example](#8-road-network-as-a-graph--concrete-example)
9. [Quick Reference Cheat Sheet](#9-quick-reference-cheat-sheet)

---

## 1. What is a Graph?

A **graph** is a mathematical structure made of:
- **Nodes** (also called vertices) — the "things" in the network
- **Edges** — the connections between things

For a road network:
- **Nodes** = intersections and road endpoints (geographic points)
- **Edges** = road segments connecting two intersections
- **Weights** = the distance (in km) or travel time of each segment

**Real-world example (your sample.osm):**
```
Node 0 (IIT Main Gate) ──0.087km──  Node 1  ──0.087km──  Node 2
                                                               │
                                                           0.078km (oneway ↓)
                                                               │
                                                           Node 3 ──0.078km──  Node 4
                                                                                    │
                                                                               Node 5 ── Node 6 ── Node 7
```

---

## 2. Graph Terminology

| Term | Definition | In your project |
|------|-----------|-----------------|
| **Directed** | Edges have direction (A→B ≠ B→A) | Oneway roads |
| **Undirected** | Edges go both ways (A↔B) | Two-way roads |
| **Weighted** | Each edge has a numeric value | Distance in km |
| **Path** | Sequence of nodes connected by edges | The routing result |
| **Adjacent** | Two nodes connected directly by an edge | `graph.neighbors(u)` |
| **Degree** | Number of edges at a node | Number of roads at an intersection |

Your graph is **directed** (all edges are one-directional, but two-way roads add edges in BOTH directions) and **weighted** (Haversine distance).

---

## 3. Ways to Store a Graph

### 3.1 Adjacency Matrix

A 2D array where `matrix[u][v] = weight` if there's an edge from u to v, else 0.

```
      0      1      2      3
  0 [ 0   0.087   0      0   ]
  1 [0.087  0   0.087    0   ]
  2 [ 0   0.087   0    0.078 ]
  3 [ 0     0     0      0   ]
```

**Problem:** For N nodes, uses O(N²) memory. A city with 500,000 nodes needs a 500,000 × 500,000 matrix = 250 billion entries ≈ **2 terabytes**. Completely infeasible.

### 3.2 Adjacency List — Your Choice

Each node stores only the list of its **actual neighbors** (not all N nodes):

```
Node 0: [(1, 0.087km)]
Node 1: [(0, 0.087km), (2, 0.087km)]
Node 2: [(1, 0.087km), (3, 0.078km)]
Node 3: [(4, 0.078km)]                ← oneway: no back-edge to 2
...
```

**Memory:** O(N + E) where E = number of edges. For a typical city graph with 500K nodes and 1.2M edges — only ~60 MB. 

Your `Graph` class uses `unordered_map<NodeType, vector<Edge>>` as the adjacency list.

---

## 4. Your `Graph<NodeType, WeightType>` Template

```cpp
template <typename NodeType, typename WeightType = double>
class Graph {
    std::unordered_map<NodeType, std::vector<Edge>> adj_list_;
    int edge_count_ = 0;
    ...
};
```

`Graph` is a **class template** — you can instantiate it with different types:
- `Graph<int, double>` — your actual use (dense IDs as nodes, km as weights)
- `Graph<string, int>` — hypothetically: city names as nodes, minutes as weights
- `Graph<int, int>` — unweighted (or integer weights)

### 4.1 The `Edge` struct

```cpp
struct Edge {
    NodeType   to;      // destination node
    WeightType weight;  // edge cost (km)
};
```

Stored in `vector<Edge>` per source node. Simple and cache-friendly.

### 4.2 Core Methods Explained

**`addNode(u)`** — O(1) average:
```cpp
void addNode(NodeType u) {
    if (!hasNode(u)) {
        adj_list_[u] = std::vector<Edge>();   // Empty neighbor list
    }
}
```
Inserts a key in the `unordered_map` with an empty vector. If already present, does nothing.

**`addEdge(u, v, weight, bidirectional)`** — O(1) average:
```cpp
void addEdge(NodeType u, NodeType v, WeightType weight = 1, bool bidirectional = true) {
    addNode(u);  addNode(v);
    adj_list_[u].push_back({v, weight});     // u → v
    edge_count_++;
    if (bidirectional) {
        adj_list_[v].push_back({u, weight}); // v → u (two-way roads)
        edge_count_++;
    }
}
```

**`neighbors(u)`** — O(1) average:
```cpp
const std::vector<Edge>& neighbors(NodeType u) const {
    auto it = adj_list_.find(u);
    if (it != adj_list_.end()) return it->second;
    static const std::vector<Edge> empty;
    return empty;   // Safe return for unknown node
}
```
Returns a **const reference** — no copy. A\* reads this frequently; avoiding copies is critical for performance. The `static` empty vector is a safe sentinel for unknown nodes.

---

## 5. The ID Compression Problem

OSM assigns **globally unique 64-bit integer IDs** to every node on the entire planet.

Real IDs look like: `4294967296`, `7823641092`, `9812734521`

**The naive approach (wrong):**
```cpp
std::vector<GeoNode> nodes(9812734521);
// Array size: 9.8 billion elements × 24 bytes = ~235 GB. CRASH.
```

**The correct approach — IDMapper:**

Assign new sequential IDs starting at 0 as we *encounter* OSM nodes:

```
First node seen:  osm_id=1001 → dense_id=0
Second node seen: osm_id=1002 → dense_id=1
Third node seen:  osm_id=1003 → dense_id=2
...
N-th node seen:   osm_id=???? → dense_id=N-1
```

Now: `std::vector<GeoNode> nodes(N)` — only as large as needed.

---

## 6. Your `IDMapper` Class — Complete Walkthrough

```cpp
class IDMapper {
    std::unordered_map<long long, int> osm_to_dense_;  // osm_id → dense_id
    std::vector<long long>             dense_to_osm_;  // dense_id → osm_id
    int                                next_id_ = 0;   // next available dense ID
```

Two maps for **bidirectional translation**:
- `osm_to_dense_`: used during parsing (look up by OSM ID)
- `dense_to_osm_`: used for output/debugging (look up by dense ID)

**`getOrCreate(osm_id)`:**
```cpp
int getOrCreate(long long osm_id) {
    auto it = osm_to_dense_.find(osm_id);
    if (it != osm_to_dense_.end()) {
        return it->second;       // Already seen → return existing dense ID
    }

    int dense_id = next_id_++;   // Assign next sequential ID
    osm_to_dense_[osm_id] = dense_id;
    dense_to_osm_.push_back(osm_id);
    return dense_id;
}
```

Called for both endpoints of every road segment. First encounter → assigns new ID. Repeated encounter → returns existing ID. O(1) average (hash map).

**`getDense(osm_id)`** — lookup-only (throws if not found):
```cpp
int getDense(long long osm_id) const {
    auto it = osm_to_dense_.find(osm_id);
    if (it != osm_to_dense_.end()) return it->second;
    throw std::out_of_range("OSM ID not registered in IDMapper.");
}
```

**`getOSM(dense_id)`** — reverse lookup:
```cpp
long long getOSM(int dense_id) const {
    if (dense_id < 0 || dense_id >= static_cast<int>(dense_to_osm_.size()))
        throw std::out_of_range("Dense ID out of range.");
    return dense_to_osm_[dense_id];   // O(1) vector index access
}
```

---

## 7. How Graph + IDMapper + GeoNode Work Together

These three data structures are always used together. Think of them as a system:

```
GeoNode nodes[]       IDMapper            Graph<int,double>
─────────────────     ──────────────────  ────────────────────────
Index │ lat  │ lon    osm_id ↔ dense_id   Node │ Neighbors
──────────────────    ──────────────────  ─────────────────────────
  0   │22.31 │87.31   1001   ↔   0        0    │ [(1, 0.087)]
  1   │22.31 │87.31   1002   ↔   1        1    │ [(0,0.087),(2,0.087)]
  2   │22.32 │87.31   1003   ↔   2        2    │ [(1,0.087),(3,0.078)]
  3   │22.32 │87.31   1004   ↔   3        3    │ [(4, 0.078)]
  ...                 ...                 ...
```

**During routing (A*):** works entirely with dense IDs (integers). Fast.

**During output (GeoJSON):** `nodes[dense_id]` gives lat/lon for each node in the path.

**During debugging:** `mapper.getOSM(dense_id)` gives back the original OSM ID.

---

## 8. Road Network as a Graph — Concrete Example

Using `sample.osm` nodes 1001–1008 after parsing:

```
Dense IDs assigned:
  1001→0, 1002→1, 1003→2, 1004→3, 1005→4, 1006→5, 1007→6, 1008→7

Graph edges (bidirectional unless marked →):
  Way 2001 (residential, two-way):   0↔1, 1↔2
  Way 2002 (secondary, oneway→):     2→3, 3→4
  Way 2003 (tertiary, two-way):      4↔5, 5↔6, 6↔7

Adjacency list:
  0: [(1, 0.087)]
  1: [(0, 0.087), (2, 0.087)]
  2: [(1, 0.087), (3, 0.078)]     ← note: no back-edge from 3 to 2 (oneway)
  3: [(4, 0.078)]
  4: [(3, 0.078), (5, 0.078)]     ← 3→4 from oneway + 4↔5 from two-way
  5: [(4, 0.078), (6, 0.078)]
  6: [(5, 0.078), (7, 0.078)]
  7: [(6, 0.078)]
```

A\* query from node 0 to node 7:
- Optimal path: 0 → 1 → 2 → 3 → 4 → 5 → 6 → 7
- Total distance: ~0.565 km

---

## 9. Quick Reference Cheat Sheet

```
CONCEPT          YOUR CODE                  EXPLANATION
────────────────────────────────────────────────────────────────────
Graph node       int (dense ID)             A road intersection
Graph edge       Graph::Edge{to, weight}    A road segment
Adj list         unordered_map<int,         O(1) node lookup
                   vector<Edge>>
OSM ID           long long (64-bit)         Global unique ID (huge)
Dense ID         int (sequential, small)    Array index (0,1,2...)
IDMapper         unordered_map (both ways)  Translates OSM ↔ dense
GeoNode          {osm_id, lat, lon}         Geographic data per node
────────────────────────────────────────────────────────────────────
addEdge(u,v,w,true)   → two edges stored   two-way road
addEdge(u,v,w,false)  → one edge stored    oneway road
neighbors(u)          → const vector<Edge>& used by A*
────────────────────────────────────────────────────────────────────
```

---

*Previous: [03 — GeoJSON Explained](./03_GeoJSON_explained.md)*
*Next: [05 — Haversine Formula](./05_haversine_formula.md)*
