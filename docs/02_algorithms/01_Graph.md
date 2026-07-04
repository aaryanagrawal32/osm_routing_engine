# 01 — include/Graph.hpp

**Source file:** [include/Graph.hpp](../../include/Graph.hpp)
**Complexity:** `addNode`/`addEdge`/`hasNode` = O(1) avg; `hasEdge` = O(degree); `getAllNodes` = O(N)
**Role:** The core generic data structure of the entire project. A directed/undirected weighted graph using an adjacency list representation. Every OSM road network node and edge is stored in this class.

---

## Part 0 — Prerequisites

### Adjacency List vs Adjacency Matrix

| | Adjacency List | Adjacency Matrix |
|---|---|---|
| Memory | O(V + E) | O(V²) |
| Check edge (u,v) | O(degree(u)) | O(1) |
| Enumerate neighbors | O(degree(u)) | O(V) |
| Best for | Sparse graphs (roads) | Dense graphs |

A road network is *sparse* — each intersection connects to at most 4–6 roads. An adjacency list (`unordered_map<node, vector<Edge>>`) is the correct choice.

### C++ Templates

A **template** is a blueprint for a class or function that works with *any* type:
```cpp
template <typename NodeType, typename WeightType = double>
class Graph { ... };
```
When you write `Graph<int, double> g;`, the compiler generates a concrete class replacing `NodeType` with `int` and `WeightType` with `double`. The `= double` is a **default template argument** — if you omit the second type, `double` is assumed.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include <unordered_map>
#include <vector>
#include <algorithm>
```
Standard library headers: `unordered_map` for the adjacency list hash table, `vector` for the edge lists, `algorithm` for utilities like `std::find`.

```cpp
template <typename NodeType, typename WeightType = double>
class Graph {
```
**User-defined class template.** `NodeType` and `WeightType` are **type parameters** — placeholders for real types provided at instantiation. This project always uses `Graph<int, double>` (dense int IDs, km-distance weights), but the class could work with strings, floats, etc.

```cpp
public:
    struct Edge {
        NodeType to;
        WeightType weight;
    };
```
**User-defined nested struct.** `Edge` is a simple record containing:
- `to` — the *destination* node (of type `NodeType`, i.e., `int` in practice)
- `weight` — the distance/cost to traverse this edge (of type `WeightType`, i.e., `double` in practice)

It is nested inside `Graph` because it conceptually belongs to it — an `Edge` only makes sense in the context of a graph.

```cpp
private:
    std::unordered_map<NodeType, std::vector<Edge>> adj_list_;
    int edge_count_ = 0;
```
Two **user-defined private member variables**:
- `adj_list_` — the adjacency list. Maps each node to the list of edges leaving it. Access `adj_list_[u]` to get all edges from node `u`.
- `edge_count_` — a manually maintained counter of total directed edges (because `adj_list_` doesn't tell us the total edge count directly without iterating).

```cpp
    void addNode(NodeType u) {
        if (!hasNode(u)) {
            adj_list_[u] = std::vector<Edge>();
        }
    }
```
**User-defined method.** `adj_list_[u] = std::vector<Edge>()` inserts a new entry into the hash map with an empty edge list, only if the node doesn't exist yet. This explicit check prevents overwriting an existing node's edges.

```cpp
    void addEdge(NodeType u, NodeType v, WeightType weight = 1, bool bidirectional = true) {
        addNode(u);
        addNode(v);
        adj_list_[u].push_back({v, weight});
        edge_count_++;
        if (bidirectional) {
            adj_list_[v].push_back({u, weight});
            edge_count_++;
        }
    }
```
**User-defined method.** `addNode(u)` and `addNode(v)` ensure both endpoints exist before adding edges. `push_back({v, weight})` uses **aggregate initialization** to create an `Edge` struct inline. When `bidirectional=true` (the default), a reverse edge `v → u` is also added. For a oneway road, `bidirectional=false` is passed.

```cpp
    bool hasNode(NodeType u) const {
        return adj_list_.find(u) != adj_list_.end();
    }
```
**User-defined method.** `adj_list_.find(u)` is a **built-in `unordered_map` method** — O(1) average. Returns `adj_list_.end()` (a sentinel) if not found. The `!=` comparison checks if the result is a real iterator (found) or the sentinel (not found).

```cpp
    bool hasEdge(NodeType u, NodeType v) const {
        auto it = adj_list_.find(u);
        if (it != adj_list_.end()) {
            for (const auto& edge : it->second) {
                if (edge.to == v) return true;
            }
        }
        return false;
    }
```
**User-defined method.** O(degree(u)) — must linearly scan all edges of `u` to check if one points to `v`. `it->second` is the `std::vector<Edge>` for node `u`. The range-based `for` loop (built-in C++11 syntax) iterates over each `Edge` in the vector.

```cpp
    const std::vector<Edge>& neighbors(NodeType u) const {
        auto it = adj_list_.find(u);
        if (it != adj_list_.end()) {
            return it->second;
        }
        static const std::vector<Edge> empty;
        return empty;
    }
```
**User-defined method.** Returns a `const` reference (avoids copying the entire vector) to the edge list of node `u`. The `static const` empty vector trick is important: we need to return a *reference*, but a local variable would be destroyed when the function returns (dangling reference). A `static` variable persists for the lifetime of the program, so returning a reference to it is safe.

```cpp
    int nodeCount() const { return adj_list_.size(); }
    int edgeCount() const { return edge_count_; }
```
**User-defined methods.** `adj_list_.size()` is a **built-in `unordered_map` method** returning the number of keys. `edge_count_` is returned directly because summing all edge list lengths would be O(N+E).

```cpp
    std::vector<NodeType> getAllNodes() const {
        std::vector<NodeType> nodes;
        nodes.reserve(adj_list_.size());
        for (const auto& pair : adj_list_) {
            nodes.push_back(pair.first);
        }
        return nodes;
    }
```
**User-defined method.** `nodes.reserve(n)` is a **built-in `vector` method** that pre-allocates memory for `n` elements — avoids repeated reallocations. `pair.first` is the key (node ID) of each hash map entry.

---

## Part 2 — Worked Example: Building sample.osm's Graph

Parsing way 2001 (nodes 1001→1002→1003, bidirectional):
```text
addEdge(0, 1, 0.0857, true)  → adj_list_[0] = [{to:1, w:0.0857}]
                               adj_list_[1] = [{to:0, w:0.0857}]
                               edge_count_ = 2

addEdge(1, 2, 0.0870, true)  → adj_list_[1] = [{to:0,w:0.0857},{to:2,w:0.0870}]
                               adj_list_[2] = [{to:1, w:0.0870}]
                               edge_count_ = 4
```

---

## Key Takeaways

| Method | Complexity | Notes |
|---|---|---|
| `addNode` | O(1) avg | Safe to call multiple times — idempotent |
| `addEdge` | O(1) avg | Creates both nodes automatically |
| `hasNode` | O(1) avg | Hash map lookup |
| `hasEdge` | O(deg(u)) | Linear scan of neighbor list |
| `neighbors` | O(1) | Returns reference — no copy |
| `getAllNodes` | O(N) | Iterates entire hash map |
