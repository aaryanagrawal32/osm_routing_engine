# Interview Preparation — DSA Questions

This document compiles the key Data Structures and Algorithms questions an interviewer is likely to ask based on the OSM Routing Engine project. Each question includes a model answer grounded in what was actually built.

---

## Graph Theory

**Q1: What is an adjacency list and why did you choose it over an adjacency matrix?**
> An adjacency list maps each node to the list of its outgoing edges. It uses O(V + E) memory. An adjacency matrix uses O(V²) memory — for a road network with 50,000 nodes, that's 2.5 billion entries. Road graphs are *sparse* (average degree ~4), so an adjacency list is orders of magnitude more efficient. We implemented it as `std::unordered_map<int, std::vector<Edge>>`.

**Q2: What is the time complexity of each `Graph` method?**
| Method | Complexity | Why |
|---|---|---|
| `addNode` | O(1) avg | Hash map insert |
| `addEdge` | O(1) avg | Two `push_back` calls |
| `hasNode` | O(1) avg | Hash map lookup |
| `hasEdge` | O(deg(u)) | Linear scan of neighbor list |
| `neighbors` | O(1) | Returns reference to existing vector |
| `nodeCount` | O(1) | Returns hash map `.size()` |

**Q3: What is the difference between BFS, Dijkstra, and A*?**
| Algorithm | Finds | Complexity | Heuristic |
|---|---|---|---|
| BFS | Shortest path (unweighted) | O(V + E) | None |
| Dijkstra | Shortest path (weighted) | O((V+E) log V) | None |
| A* | Shortest path (weighted) | O((V+E) log V) worst, much better in practice | Yes — guides expansion toward goal |

**Q4: Why is A* better than Dijkstra for geographic routing?**
> Dijkstra expands in *all* directions equally — it's like searching a full circle. A* uses the Haversine distance as a heuristic to guide the search *toward* the destination. In the sample.osm test, Dijkstra would visit all 8 nodes; A* visited all 8 too (small graph), but on a city-scale graph of 50,000 nodes, A* might only visit 1,200 — roughly a 40x speedup.

**Q5: What is an admissible heuristic?**
> A heuristic `h(n)` is admissible if it *never overestimates* the true cost to reach the goal from node `n`. The Haversine formula computes the great-circle distance — the shortest possible path between two points on Earth's surface. Any real road must be at least this long. Therefore `h(n) ≤ actual_distance(n, goal)` always holds. An admissible heuristic guarantees A* finds the *optimal* (shortest) path.

**Q6: Explain the "stale entry" optimization in your A* implementation.**
> When we find a cheaper path to a node, we push a new entry into the priority queue instead of updating the old one (in-place updates would require a Fibonacci heap). This means the queue can contain multiple entries for the same node. When we pop a node, we check if its f-score matches our best known estimate. If the popped f-score is higher than `g[current] + h(current, dst)`, the entry is stale — we skip it. This avoids the O(log N) update cost at the expense of slightly more memory.

---

## Priority Queues

**Q7: How does `std::priority_queue` work internally?**
> It maintains a binary max-heap in a `std::vector`. The heap property guarantees the root is always the maximum element (`top()` = O(1)). Insertions and deletions (`push` / `pop`) are O(log N). We used `std::greater<>` as the comparator to flip it into a min-heap (smallest f-score at top).

**Q8: Why is a min-heap correct for A*?**
> A* requires always expanding the node with the *smallest* `f(n) = g(n) + h(n)` next — the most promising unexplored node. A min-heap provides O(1) access to this minimum element and O(log N) insertion.

---

## Time and Space Complexity

**Q9: What is the overall complexity of your routing pipeline?**
| Stage | Time | Space |
|---|---|---|
| OSM Parsing | O(N + E) | O(N + E) |
| IDMapper | O(N) total | O(N) |
| Graph construction | O(E) | O(V + E) |
| A* search | O((V+E) log V) | O(V) |
| GeoJSON export | O(path length) | O(path length) |

**Q10: Why is IDMapper O(1) per operation?**
> It uses `std::unordered_map` — a hash table — for both `osm_to_dense_` and `dense_to_osm_` lookups. Hash tables give O(1) average-case insert and lookup. The vector `dense_to_osm_` provides O(1) reverse lookup by index. Worst case degrades to O(N) if there are many hash collisions, but this is astronomically rare with good hash functions.

---

## Algorithms

**Q11: How does path reconstruction work in A*?**
> During the search, we maintain a `came_from` map: `came_from[v] = u` means "we reached v from u via the optimal path". After reaching the destination, we trace backwards: `dst → came_from[dst] → came_from[came_from[dst]] → ... → src`. This gives us the path in reverse, so we call `std::reverse` to flip it.

**Q12: Why is your Graph template generic but you only use `Graph<int, double>`?**
> The generic `Graph<NodeType, WeightType>` design follows the principle of **separation of concerns** — the graph data structure doesn't need to know about OSM IDs, kilometers, or routing. It could be reused for a different problem (string-labeled social network, integer-weighted flow network, etc.) without modification. For OSM routing, `int` dense IDs and `double` km weights are the natural choice.
