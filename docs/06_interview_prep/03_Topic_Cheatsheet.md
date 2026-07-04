# Interview Preparation — Topic Cheatsheet

Quick-reference card for every major concept in this project. Use this before an interview to refresh your memory in 10 minutes.

---

## Complexity Quick Reference

| Component | Operation | Time | Space |
|---|---|---|---|
| `IDMapper` | `getOrCreate` / `getDense` / `contains` | O(1) avg | O(N) |
| `IDMapper` | `getOSM` | O(1) | — |
| `Graph` | `addNode`, `addEdge`, `hasNode` | O(1) avg | O(V + E) |
| `Graph` | `hasEdge` | O(degree) | — |
| `Graph` | `neighbors` | O(1) | — |
| `Haversine` | `distance` | O(1) | O(1) |
| `OSMParser` | `parse` | O(N + E) | O(N + E) |
| `A*` | `astar` | O((V+E) log V) worst | O(V) |
| `GeoJSONExporter` | `toGeoJSON` | O(path length) | O(path length) |

---

## Key Formulas to Memorize

**Haversine:**
```text
a = sin²(Δlat/2) + cos(lat₁) × cos(lat₂) × sin²(Δlon/2)
c = 2 × arcsin(√a)
d = R × c     (R = 6371 km)
```

**A* priority:**
```text
f(n) = g(n) + h(n)
  g(n) = actual cost from source to n
  h(n) = estimated cost from n to destination (Haversine)
```

---

## Design Decisions — One-Line Summaries

| Decision | Why |
|---|---|
| `unordered_map` adjacency list | Sparse graph; O(1) avg operations vs O(log N) for `map` |
| IDMapper with dense re-indexing | 64-bit OSM IDs can't be array indices (72 GB memory) |
| Two-pass XML parsing | OSM doesn't guarantee `<node>` before `<way>` in file order |
| Haversine as A* heuristic | It's admissible — never overestimates → A* is optimal |
| Lambda bridge for heuristic | Decouples A* (int IDs) from geographic lookup (GeoNode) |
| `static` methods on parsers | No per-instance state; cleaner call site |
| Template `Graph` and `astar` | Reusable for any NodeType/WeightType; must be header-only |
| `[longitude, latitude]` in GeoJSON | RFC 7946 standard — opposite to intuition |
| `constexpr` for math constants | Type-safe, scoped alternative to `#define`; computed at compile time |
| `FetchContent` for dependencies | Zero-install build — no system library setup needed |

---

## C++ Features Used

| Feature | Where Used | Why |
|---|---|---|
| Templates | `Graph<int,double>`, `astar` | Generic reusable code |
| `std::unordered_map` | `IDMapper`, `Graph`, A* `g_score` | O(1) hash map |
| `std::priority_queue` with `std::greater` | `astar` | Min-heap for A* open set |
| Structured bindings `auto [a, b]` | A* loop | C++17 — cleaner pair unpacking |
| `std::function` | A* heuristic parameter | Type-erased callable — accepts any lambda |
| Lambda with capture `[&nodes]` | `main_routing.cpp` heuristic | Closes over local state |
| `std::filesystem::create_directories` | `main_routing.cpp` | C++17 — cross-platform directory creation |
| `std::ostringstream` + `std::fixed` | `GeoJSONExporter` | Precision-controlled string building |
| `#pragma once` | All headers | Include guard — prevents duplicate definitions |
| RAII | `Timer`, `std::ofstream` | Resources released automatically on scope exit |

---

## Common Gotchas / Bug Patterns

| Bug | Where It Happens | Prevention |
|---|---|---|
| `[lat, lon]` instead of `[lon, lat]` | GeoJSON coordinates | Always write `node.lon` before `node.lat` |
| Using OSM ID as array index | Direct use without IDMapper | Always go through `mapper.getDense()` first |
| Accessing `path.front()` on empty path | After A* returns | Check `path.empty()` before accessing; use `ASSERT_FALSE` in tests |
| Floating-point equality `==` | Haversine test | Use `EXPECT_NEAR` or `EXPECT_DOUBLE_EQ` instead |
| Relative path in tests | `../../../data/sample.osm` | Remember tests run from `build/tests/osm/` |
| Missing `pugixml` link | Any target using `OSMParser` | Add `pugixml` to `target_link_libraries` in CMakeLists |
| Template definition in `.cpp` | If you split `Graph` or `astar` | Templates must be fully defined in headers |

---

## Three-Sentence Project Summary (Elevator Pitch)

> "I built a complete C++17 OSM routing engine from scratch — no external routing libraries. It parses raw OpenStreetMap XML, compresses sparse 64-bit node IDs into a compact adjacency list, and finds shortest paths with A* using the Haversine great-circle distance as an admissible geographic heuristic. The result is exported as GeoJSON and visualised on a Leaflet.js map, with a full GoogleTest suite covering all components."

---

## Follow-up Questions You Should Be Ready to Expand On

- "How would you scale this to a full city like London or NYC?" *(→ memory mapping, disk-based graph, contracted hierarchies)*
- "What if you wanted fastest route instead of shortest?" *(→ replace Haversine weights with travel time using OSM `maxspeed` tag)*
- "How would you handle real-time traffic updates?" *(→ edge weight updates, incremental re-routing, or D* Lite algorithm)*
- "What is the difference between A* and Bidirectional A*?" *(→ Bidirectional runs two simultaneous A* searches from both ends, meeting in the middle — ~4x speedup)*
- "Why not just use Dijkstra's algorithm?" *(→ Dijkstra is O((V+E) log V) but explores all directions; A* prunes the search space dramatically with a heuristic)*
