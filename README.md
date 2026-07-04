<p align="center">
  <h1 align="center">🗺️ OSM Routing Engine</h1>
  <p align="center">
    A high-performance C++17 shortest-path routing engine that parses raw OpenStreetMap data, constructs a weighted road graph, and computes optimal routes using A* search with a geographic heuristic — all from scratch with zero routing-library dependencies.
  </p>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue?style=flat-square&logo=cplusplus" alt="C++17"/>
  <img src="https://img.shields.io/badge/Build-CMake%203.15+-064F8C?style=flat-square&logo=cmake" alt="CMake"/>
  <img src="https://img.shields.io/badge/Tests-Google%20Test-4285F4?style=flat-square&logo=google" alt="GTest"/>
  <img src="https://img.shields.io/badge/Visualizer-Leaflet.js-199900?style=flat-square&logo=leaflet" alt="Leaflet"/>
  <img src="https://img.shields.io/badge/License-MIT-green?style=flat-square" alt="License"/>
</p>

---

## ✨ Features

- **End-to-end pipeline** — `.osm` XML → parsed graph → shortest path → GeoJSON → interactive map, with zero manual steps
- **A\* pathfinding** with an admissible Haversine (great-circle) heuristic guaranteeing optimal routes
- **Memory-efficient ID compression** — maps sparse 64-bit OSM IDs to dense sequential indices, reducing memory from O(max_id) to O(N)
- **Real-world data support** — handles actual OpenStreetMap exports with 15 road types, oneway streets, and disconnected segments
- **Browser-based visualizer** — Leaflet.js web app renders computed routes on real OSM map tiles
- **Comprehensive test suite** — 5 Google Test modules covering graph, ID mapper, parser, haversine, and full routing correctness

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                         DATA PIPELINE                               │
└─────────────────────────────────────────────────────────────────────┘

  .osm file ──► OSMParser ──► Graph<int,double> ──► A* Search ──► GeoJSON ──► 🗺️ Map
                (pugixml)     + IDMapper              (Haversine    (Leaflet.js
                              + GeoNode[]              heuristic)    visualizer)
```

| Component | File | Responsibility |
|-----------|------|----------------|
| **OSMParser** | `src/osm/OSMParser.cpp` | Two-pass XML parsing: extracts nodes, filters highway ways, builds weighted graph |
| **Graph\<T,W\>** | `include/Graph.hpp` | Generic templated adjacency list with O(1) edge insertion |
| **IDMapper** | `include/osm/IDMapper.hpp` | Bidirectional sparse→dense ID compression via hash map |
| **Haversine** | `include/osm/Haversine.hpp` | Great-circle distance on WGS-84 sphere — edge weights + A\* heuristic |
| **A\* Search** | `include/algorithms/AStar.hpp` | Priority-queue-based pathfinding with lazy deletion of stale entries |
| **GeoJSONExporter** | `src/osm/GeoJSONExporter.cpp` | Serializes path to RFC 7946 GeoJSON with `[lon, lat]` coordinate order |
| **Visualizer** | `visualizer/map.html` | Leaflet.js web app with file upload, auto-fit bounds, route stats overlay |

---

## 📁 Project Structure

```
OSM_routing_engine/
├── CMakeLists.txt               # Root build config (C++17, FetchContent for pugixml)
├── apps/
│   └── routing/main_routing.cpp # CLI application — wires parser → A* → exporter
├── include/
│   ├── Graph.hpp                # Template adjacency list
│   ├── Timer.hpp                # High-resolution benchmarking timer
│   ├── osm/
│   │   ├── OSMParser.hpp        # XML parser declarations
│   │   ├── IDMapper.hpp         # Sparse ↔ dense ID mapping
│   │   ├── Haversine.hpp        # GeoNode struct + distance formula
│   │   └── GeoJSONExporter.hpp  # Output serialization
│   └── algorithms/
│       └── AStar.hpp            # A* with pluggable heuristic
├── src/osm/
│   ├── OSMParser.cpp            # Parser implementation (two-pass, 15 road types)
│   └── GeoJSONExporter.cpp      # GeoJSON string builder + file writer
├── tests/osm/
│   ├── test_graph.cpp           # Graph structure unit tests
│   ├── test_idmapper.cpp        # ID compression correctness
│   ├── test_haversine.cpp       # Distance formula accuracy
│   ├── test_parser.cpp          # End-to-end parsing validation
│   └── test_routing.cpp         # Full routing pipeline integration tests
├── data/
│   └── sample.osm               # Test dataset (IIT Kharagpur area, 8 nodes)
├── output/
│   └── route.geojson            # Generated route output
├── visualizer/
│   ├── map.html                 # Browser-based route viewer
│   └── map.js                   # Leaflet.js rendering logic
└── docs/                        # In-depth technical documentation
```

---

## 🚀 Getting Started

### Prerequisites

- **C++17 compiler** — GCC 8+, Clang 7+, or MSVC 19.14+
- **CMake 3.15+**
- **Git** (for FetchContent to pull dependencies)

> `pugixml` and `Google Test` are fetched automatically at build time — no manual installation required.

### Build

```bash
git clone https://github.com/<your-username>/OSM_routing_engine.git
cd OSM_routing_engine

cmake -B build
cmake --build build
```

### Run

```bash
# Route between two OSM node IDs
./build/apps/osm_router data/sample.osm 1001 1008
```

**Sample output:**
```
========================================
      OSM ROUTING ENGINE V1.0
========================================
[1/5] Parsing OSM XML...
      Nodes: 8
      Edges: 14
      Time:  0.45 ms
[2/5] Validating Source/Dest...
      Mapped successfully.
[3/5] Initializing A* Heuristics...
      Ready.
[4/5] Executing A* Search...
      Path found! (8 nodes)
      Search Time:   0.02 ms
      Nodes Visited: 8
[5/5] Exporting to GeoJSON...
      Saved to: output/route.geojson
========================================
Total Distance: 0.575162 km
Total Time:     1.23 ms
========================================
```

### Visualize

Open `visualizer/map.html` in any browser → upload `output/route.geojson` → see the route rendered on OpenStreetMap tiles.

### Test

```bash
ctest --test-dir build -V
```

Runs 5 test suites: `test_graph`, `test_idmapper`, `test_haversine`, `test_parser`, `test_routing`.

---

## 🌍 Using Real-World Data

### Option A: Overpass API (recommended for small areas)

Download a bounding box directly as `.osm` XML:

```bash
# IIT Kharagpur campus area (~2 MB)
curl -o data/kharagpur.osm \
  "https://overpass-api.de/api/map?bbox=87.28,22.28,87.37,22.38"

./build/apps/osm_router data/kharagpur.osm <source_id> <dest_id>
```

### Option B: Geofabrik (large regions)

Download pre-extracted regional dumps from [download.geofabrik.de](https://download.geofabrik.de/) and extract a sub-region with [Osmium CLI](https://osmcode.org/osmium-tool/).

---

## 🧪 Test Coverage

| Test Suite | Tests | Covers |
|------------|-------|--------|
| `test_graph` | Graph construction, edge queries, neighbor lookups | `Graph.hpp` |
| `test_idmapper` | getOrCreate, getDense, getOSM, boundary cases | `IDMapper.hpp` |
| `test_haversine` | Distance accuracy against known values, edge cases | `Haversine.hpp` |
| `test_parser` | XML parsing, node count, edge count, highway filtering | `OSMParser.cpp` |
| `test_routing` | End-to-end routing, path correctness, oneway enforcement, no-path cases | `AStar.hpp` + full pipeline |

---

## ⏱️ Benchmarks

The routing engine was benchmarked on a standard laptop (Intel i7, 16GB RAM) using real OpenStreetMap extracts of varying sizes. The table below demonstrates the O(N) memory scaling and extremely low latency of the A* search on dense real-world road networks:

| Dataset | Nodes | Edges | Parse Time | A* Search Time | Route Length |
|---------|-------|-------|------------|----------------|--------------|
| **sample.osm** (Synthetic) | 8 | 12 | 0.69 ms | 0.14 ms | 0.575 km |
| **IIT KGP Campus** (Real) | 7,702 | 16,134 | 10.28 ms | 0.13 ms | 0.038 km |
| **Kolkata Extract** (Real) | 275,486 | 579,033 | 557.83 ms | 0.15 ms | 0.895 km |

*Note: The fast A\* search times are a direct result of contiguous memory lookups (via `IDMapper` dense IDs) and the tight admissibility bounds of the Haversine heuristic.*

---

## 🔑 Technical Highlights

### Memory-Efficient ID Compression
OSM assigns globally-unique 64-bit IDs (e.g., `9,812,734,521`). Naively indexing arrays by these IDs would require **~78 GB** of memory. `IDMapper` compresses these into dense sequential indices `0, 1, 2, ...` via a bidirectional hash map, reducing memory to **O(N)** where N is the number of unique road nodes.

### Admissible A\* Heuristic
The Haversine formula computes the great-circle distance on Earth's surface — the **shortest physically possible** distance between two points. Since no road can be shorter than a straight line, the heuristic **never overestimates**, satisfying A\*'s admissibility condition and guaranteeing optimal shortest paths.

### A* vs Dijkstra (Why Heuristics Matter)
The routing engine implements both A* and Dijkstra's algorithm for direct comparison. While both guarantee the optimal shortest path, A*'s geographic heuristic allows it to "guide" the search towards the destination. On large real-world datasets, A* visits significantly fewer nodes than Dijkstra's uninformed search, dramatically reducing query times while yielding the exact same route.

### Robust Dirty-Data Handling
Real OSM exports contain rivers, building outlines, disconnected nodes, and incomplete way references. The parser gracefully handles all of these: filtering non-highway ways against a 15-type allowlist, skipping dangling node references, and validating source/destination reachability before routing.

### Two-Pass XML Parsing
OSM `<way>` elements reference `<node>` IDs that may be defined later in the file. A two-pass strategy (nodes first, ways second) ensures correct resolution regardless of element ordering — critical for robustness with real-world OSM exports.

---

## 📚 Documentation

Detailed learning guides are available in [`docs/learning/`](docs/learning/):

| # | Document | Topic |
|---|----------|-------|
| 01 | [OSM Explained](docs/learning/01_OSM_explained.md) | OpenStreetMap data model, nodes/ways/relations, tags |
| 02 | [XML & pugixml](docs/learning/02_XML_and_pugixml.md) | XML format, DOM parsing, pugixml API walkthrough |
| 03 | [GeoJSON](docs/learning/03_GeoJSON_explained.md) | GeoJSON spec, coordinate order, output pipeline |
| 04 | [Graph & IDMapper](docs/learning/04_graph_and_IDMapper.md) | Adjacency lists, sparse-to-dense ID compression |
| 05 | [Haversine Formula](docs/learning/05_haversine_formula.md) | Geographic distance math, admissibility proof |
| 06 | [A\* Algorithm](docs/learning/06_astar_algorithm.md) | BFS → Dijkstra → A\*, priority queues, code walkthrough |
| 07 | [Full Pipeline](docs/learning/07_full_pipeline.md) | End-to-end trace through every component |
| 08 | [Leaflet & Visualizer](docs/learning/08_leaflet_and_visualizer.md) | Web maps, tile layers, FileReader API, Leaflet.js walkthrough |
| 09 | [Main Routing Deep Dive](docs/learning/09_main_routing_deep_dive.md) | Detailed walkthrough of main routing application |
| 10 | [C++ Compilation Process](docs/learning/10_cpp_compilation_process.md) | Explanation of the C++ build process |
| 11 | [Dijkstra vs A*](docs/learning/11_dijkstra_vs_astar.md) | Comparison of uninformed vs heuristic-guided search |

---

## 🛠️ Built With

| Technology | Purpose |
|------------|---------|
| **C++17** | Core language (structured bindings, `std::filesystem`, `constexpr`) |
| **CMake** | Cross-platform build system with `FetchContent` dependency management |
| **pugixml** | Lightweight DOM-based XML parser for `.osm` files |
| **Google Test** | Unit testing framework (auto-fetched via CMake) |
| **Leaflet.js** | Interactive web map rendering with OpenStreetMap tiles |
| **GeoJSON (RFC 7946)** | Standard geographic data interchange format |

---

## 📄 License

This project is open source under the [MIT License](LICENSE).

---

<p align="center"><i>Built from scratch as a systems programming + algorithms project — no routing-library dependencies.</i></p>
