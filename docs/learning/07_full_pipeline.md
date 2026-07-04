# 07 — End-to-End Pipeline Walkthrough

> **Context for this project:** This document traces a single routing query from the moment you run your executable to the moment a route appears in the browser. It ties together every component explained in files 01–06 and shows the role of every file in the codebase.

---

## Table of Contents

1. [The Big Picture — Complete Data Flow](#1-the-big-picture--complete-data-flow)
2. [Project File Map — Every File and Its Role](#2-project-file-map--every-file-and-its-role)
3. [Phase 1: Build System (CMake + FetchContent)](#3-phase-1-build-system-cmake--fetchcontent)
4. [Phase 2: Parsing — `.osm` → Graph](#4-phase-2-parsing--osm--graph)
5. [Phase 3: Routing — Graph → Path](#5-phase-3-routing--graph--path)
6. [Phase 4: Export — Path → GeoJSON](#6-phase-4-export--path--geojson)
7. [Phase 5: Visualization — GeoJSON → Map](#7-phase-5-visualization--geojson--map)
8. [A Concrete Query Traced End-to-End](#8-a-concrete-query-traced-end-to-end)
9. [How the Components Interface](#9-how-the-components-interface)
10. [Quick Reference: Component Responsibilities](#10-quick-reference-component-responsibilities)

---

## 1. The Big Picture — Complete Data Flow

```
 ┌─────────────────────────────────────────────────────────────────┐
 │                  OSM ROUTING ENGINE PIPELINE                    │
 └─────────────────────────────────────────────────────────────────┘

  DISK                  MEMORY (C++ Program)              DISK / BROWSER
  ────                  ──────────────────────            ──────────────
                        ┌──────────────┐
  sample.osm    ──────► │  OSMParser   │ ── pugixml ──► XML DOM tree
  (XML file)            └──────┬───────┘
                               │ produces
                    ┌──────────┼───────────────┐
                    ▼          ▼               ▼
              Graph<int,   vector<GeoNode>  IDMapper
              double>       [lat/lon per    [osm↔dense
              (adj list)    dense ID]        IDs]
                    │
                    │ input to
                    ▼
             ┌──────────────┐
             │  A* Algorithm │ ← Haversine heuristic
             └──────┬───────┘
                    │ produces
                    ▼
             vector<int> path   (dense node IDs)
                    │
                    │ input to
                    ▼
          ┌──────────────────────┐
          │  GeoJSONExporter     │ ← looks up lat/lon in nodes[]
          └──────────┬───────────┘
                     │ writes
                     ▼
             output/route.geojson
                     │
                     │ user uploads
                     ▼
           visualizer/map.html
           (Leaflet.js)
                     │ renders
                     ▼
            🗺  Route on map!
```

---

## 2. Project File Map — Every File and Its Role

```
OSM_routing_engine/
│
├── CMakeLists.txt              Build configuration — compiles everything
│                               Fetches pugixml and Google Test from GitHub
│
├── data/
│   ├── sample.osm              Small test OSM file (IIT KGP area, 8 nodes, 3 ways)
│   └── README_DATA.md          Instructions for downloading real OSM data
│
├── include/
│   ├── Graph.hpp               Template graph class (adjacency list)
│   │                           Graph<int,double> is the road network
│   ├── Timer.hpp               Simple wall-clock timer for benchmarking
│   └── osm/
│       ├── Haversine.hpp       GeoNode struct + Haversine distance formula
│       │                       Used: edge weights, A* heuristic, GeoJSON output
│       ├── IDMapper.hpp        OSM ID ↔ dense index compression
│       │                       Solves the "64-bit ID as array index" problem
│       ├── OSMParser.hpp       Declaration of OSMParser class
│       └── GeoJSONExporter.hpp Declaration of GeoJSONExporter class
│
├── src/
│   └── osm/
│       ├── OSMParser.cpp       Implementation: XML parsing, graph building
│       │                       Two-pass strategy: nodes first, ways second
│       └── GeoJSONExporter.cpp Implementation: path → JSON string → file
│
├── include/algorithms/
│   └── AStar.hpp               A* shortest path algorithm
│                               Generic: works with any heuristic function
│
├── apps/
│   └── ...                     Main application entry point
│                               Wires together: parser → A* → exporter
│
├── tests/
│   └── osm/                    Google Test unit tests
│                               Tests: parser correctness, ID mapper, graph edges
│
├── output/
│   └── route.geojson           OUTPUT: written by GeoJSONExporter after routing
│
└── visualizer/
    ├── map.html                Browser-based route visualizer
    │                           Uses Leaflet.js + OpenStreetMap tiles
    └── map.js                  JavaScript: file upload, GeoJSON rendering
```

---

## 3. Phase 1: Build System (CMake + FetchContent)

Before any code runs, the project must be compiled. CMake orchestrates this.

**Step 1: Configure**
```bash
mkdir build && cd build
cmake ..
```
CMake reads `CMakeLists.txt` and:
1. Checks C++ compiler, sets C++17 standard
2. Calls `FetchContent_Declare(pugixml ...)` — downloads pugixml source from GitHub into `build/_deps/pugixml-src/`
3. Calls `FetchContent_MakeAvailable(pugixml)` — compiles pugixml into a static library
4. Configures `apps/` and `tests/` subdirectories

**Step 2: Build**
```bash
cmake --build .  (or: make)
```
Compiles all `.cpp` files and links them:
```
OSMParser.cpp  ──┐
GeoJSONExporter.cpp  ──┤── linker ──► routing_engine executable
apps/main.cpp  ──┤
pugixml (static lib) ──┘
```

**Step 3: Run**
```bash
./routing_engine data/sample.osm <src_osm_id> <dst_osm_id>
```

---

## 4. Phase 2: Parsing — `.osm` → Graph

```cpp
// In main.cpp (approximately):
Graph<int, double> graph;
std::vector<GeoNode> nodes;
IDMapper mapper;

OSMParser::parse("data/sample.osm", graph, nodes, mapper);
```

**What OSMParser does internally:**

1. `pugi::xml_document doc; doc.load_file(filepath.c_str());`
   → Reads entire XML file into memory as a DOM tree

2. **Pass 1:** Iterate `<node>` elements → fill `node_map: {osm_id → GeoNode}`

3. **Pass 2:** Iterate `<way>` elements:
   - `isHighway()` → skip non-road ways
   - `isOneway()` → determine edge directionality
   - For each consecutive `<nd>` pair:
     - `mapper.getOrCreate(osm_id)` → get dense IDs (0, 1, 2, ...)
     - `nodes[dense_id] = GeoNode{...}` → store coordinates
     - `haversine::distance(u, v)` → compute edge weight
     - `graph.addEdge(dense_u, dense_v, weight, bidirectional)` → add to graph

4. After parse returns:
   - `graph` has adjacency list of dense IDs with km weights
   - `nodes` has lat/lon for each dense ID (indexed by dense ID directly)
   - `mapper` can translate any osm_id ↔ dense_id

---

## 5. Phase 3: Routing — Graph → Path

```cpp
// Convert user-provided OSM IDs to dense IDs
int src_dense = mapper.getDense(src_osm_id);
int dst_dense = mapper.getDense(dst_osm_id);

// Run A* with Haversine heuristic
auto result = algorithms::astar(
    graph, src_dense, dst_dense,
    [&nodes](int u, int v) {
        return haversine::distance(nodes[u], nodes[v]);
    }
);
```

**What A\* does:**

1. Initialize: `g_score[src_dense] = 0`, push `{h(src,dst), src}` to min-heap
2. Loop: pop node with smallest f-score
3. At destination: reconstruct path via `came_from` map
4. Return: `AStarResult{path=[0,1,2,...,dst], nodesVisited=N}`

**The heuristic lambda:**
- `[&nodes]` captures the `nodes` vector by reference
- `haversine::distance(nodes[u], nodes[v])` = straight-line km from u to dst
- Never overestimates → A\* finds globally optimal path

---

## 6. Phase 4: Export — Path → GeoJSON

```cpp
// Write the route to a GeoJSON file
GeoJSONExporter::toFile(result.path, nodes, "output/route.geojson");
```

**What GeoJSONExporter does:**

1. `totalDistance(path, nodes)` → Σ haversine(consecutive pairs) = total km
2. Build JSON string with `std::ostringstream`:
   - Root: `FeatureCollection`
   - One `Feature` with `properties` (distance, node count)
   - Geometry: `LineString` with `[lon, lat]` coordinates for each path node
3. `std::ofstream` writes the string to `output/route.geojson`

**Critical detail:** coordinates output as `[longitude, latitude]` (not `[lat, lon]`) per GeoJSON RFC 7946. This is the #1 source of bugs — getting it backwards silently places the route in the wrong location.

---

## 7. Phase 5: Visualization — GeoJSON → Map

Open `visualizer/map.html` in a browser. The user clicks "Choose File" and uploads `output/route.geojson`.

**In `map.js`:**
```javascript
// 1. Initialize Leaflet map centered on IIT KGP area
const map = L.map('map').setView([22.3149, 87.3105], 15);

// 2. Add OpenStreetMap background tiles
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    attribution: '© OpenStreetMap contributors'
}).addTo(map);

// 3. When user uploads route.geojson:
fileInput.addEventListener('change', function(e) {
    const reader = new FileReader();
    reader.onload = function(e) {
        // Parse JSON string → JavaScript object
        const geojson = JSON.parse(e.target.result);

        // Extract stats from properties
        const props = geojson.features[0].properties;
        statsEl.textContent = `Distance: ${props.total_distance_km.toFixed(3)} km`;

        // Render the LineString on the map as a colored polyline
        L.geoJSON(geojson, {
            style: { color: '#3388ff', weight: 5, opacity: 0.8 }
        }).addTo(map);
    };
    reader.readAsText(e.target.files[0]);
});
```

**Leaflet.js `L.geoJSON(data)`:**
- Reads `data.type = "FeatureCollection"` → iterates features
- For `geometry.type = "LineString"` → draws a polyline through all coordinate pairs
- Correctly uses `[longitude, latitude]` order (Leaflet knows the GeoJSON convention)
- Background tiles come from OpenStreetMap's tile server (free, CC-BY-SA licensed)

---

## 8. A Concrete Query Traced End-to-End

**Input:** Find shortest path from OSM node 1001 to OSM node 1008.

**Step 1 — Parse `sample.osm`:**
```
node_map built: {1001:GeoNode, 1002:GeoNode, ..., 1008:GeoNode, 9999:GeoNode}

Way 2001 (residential, two-way): edges 0↔1, 1↔2
Way 2002 (secondary, oneway):    edges 2→3, 3→4
Way 2003 (tertiary, two-way):    edges 4↔5, 5↔6, 6↔7

Dense ID assignments:
  1001→0, 1002→1, 1003→2, 1004→3, 1005→4, 1006→5, 1007→6, 1008→7
```

**Step 2 — Route: src=0 (osm:1001), dst=7 (osm:1008):**
```
A* explores: 0→1→2→3→4→5→6→7
path = [0, 1, 2, 3, 4, 5, 6, 7]
nodesVisited = 8 (all nodes, small graph)
```

**Step 3 — Export:**
```
nodes[0] = GeoNode{1001, 22.3149, 87.3105}
nodes[1] = GeoNode{1002, 22.3155, 87.3112}
...
nodes[7] = GeoNode{1008, 22.3185, 87.3145}

GeoJSON output:
{
  "type": "FeatureCollection",
  "features": [{
    "type": "Feature",
    "properties": {
      "total_distance_km": 0.565,
      "node_count": 8
    },
    "geometry": {
      "type": "LineString",
      "coordinates": [
        [87.310500, 22.314900],
        [87.311200, 22.315500],
        [87.311800, 22.316000],
        [87.312500, 22.316500],
        [87.313000, 22.317000],
        [87.313500, 22.317500],
        [87.314000, 22.318000],
        [87.314500, 22.318500]
      ]
    }
  }]
}
```

**Step 4 — Visualize:**
Open `map.html` → upload `route.geojson` → blue polyline appears on the IIT KGP area map, 565 meters long.

---

## 9. How the Components Interface

```
┌─────────────────┐    parse()     ┌─────────────────┐
│   OSMParser     │ ─────────────► │  Graph<int,dbl> │
│ (XML → Graph)   │                │  (adjacency lst)│
│                 │ ─────────────► │  vector<GeoNode>│
│                 │ ─────────────► │  IDMapper       │
└─────────────────┘                └────────┬────────┘
       ▲                                    │
       │ pugixml                            │ input to
       │                                   ▼
   sample.osm                     ┌─────────────────┐
                                  │   A* Algorithm  │ ◄── haversine heuristic
                                  │  (Graph → path) │
                                  └────────┬────────┘
                                           │
                                     vector<int> path
                                           │
                                           ▼
                                  ┌─────────────────────┐
                                  │  GeoJSONExporter    │ ◄── nodes[] for coords
                                  │  (path → JSON file) │
                                  └────────┬────────────┘
                                           │
                                   route.geojson
                                           │
                                           ▼
                                  ┌─────────────────┐
                                  │  map.html        │
                                  │  (Leaflet.js)    │
                                  └─────────────────┘
```

**Key interfaces:**
- `OSMParser::parse()` → fills `Graph`, `vector<GeoNode>`, `IDMapper` (by reference)
- `algorithms::astar()` → takes `Graph` + heuristic lambda → returns `AStarResult`
- `GeoJSONExporter::toFile()` → takes `path` + `nodes` → writes file
- All internal IDs are **dense ints** (0, 1, 2, ...) — OSM IDs only appear at the edges (input parsing, output if needed)

---

## 10. Quick Reference: Component Responsibilities

| Component | File(s) | Input | Output | Key Concept |
|-----------|---------|-------|--------|-------------|
| OSMParser | `OSMParser.hpp/.cpp` | `.osm` XML file | `Graph`, `nodes[]`, `IDMapper` | Two-pass XML parsing |
| Graph | `Graph.hpp` | node/edge add calls | adjacency list | Template, unordered_map |
| IDMapper | `IDMapper.hpp` | OSM IDs | dense IDs (0,1,2...) | Hash map compression |
| GeoNode | `Haversine.hpp` | osm_id, lat, lon | struct | Geographic point |
| Haversine | `Haversine.hpp` | two GeoNodes | distance (km) | Sphere distance |
| A* | `AStar.hpp` | Graph + heuristic | path (dense IDs) | f=g+h, min-heap |
| GeoJSONExporter | `GeoJSONExporter.hpp/.cpp` | path + nodes | `.geojson` file | [lon,lat] order! |
| Visualizer | `map.html`, `map.js` | `.geojson` file | Route on map | Leaflet.js |

---

*Previous: [06 — A\* Algorithm](./06_astar_algorithm.md)*
*Next: [08 — Leaflet.js & the Visualizer](./08_leaflet_and_visualizer.md)*
