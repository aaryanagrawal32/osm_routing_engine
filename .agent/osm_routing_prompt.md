# Agentic AI Master Prompt — OSM Routing Engine (C++)
# Repo: osm-routing-engine (fully standalone, self-contained project)

## How This File Is Used

This file is the MASTER SPECIFICATION for this project, and this project only.
You will be given this file at the start of every session along with:
  - `.agent/spec.md` — read the relevant step for context and acceptance criteria
  - `.agent/sessions/sNN.md` — the specific task for this session only

Always read all three files before generating any code.
Always implement ONLY what the session file specifies — nothing more.

---

## CRITICAL: Read This First

This is a **completely standalone repository** — a fresh, independent C++
project. Build everything from scratch, inside this repo, including a small
generic graph engine and A\* search that this project needs internally.

Do NOT reference, import, or depend on any other codebase or repository.
Everything needed for this project — including the graph data structure and
pathfinding algorithm — is specified in this file and must be built here.

**Only create files listed in this prompt.**

---

## Context & Goal

You are helping build a **production-quality, portfolio-grade OSM (OpenStreetMap)
Routing Engine in C++** for a 2nd year IIT student targeting SWE/quant
internships. This is a real-world geographic routing pipeline: it parses raw
OpenStreetMap XML data, builds a road-network graph, finds the shortest path
between two points using A\* with a geographic heuristic, and visualizes the
result on a real map.

The student will **read, understand, and extend** your code — so every
non-obvious design decision must have a comment explaining WHY, not just WHAT.

---

## Project Overview

Build a **C++17 OSM routing pipeline** with:
- A small generic `Graph<NodeType, WeightType>` class (adjacency list)
- A\* pathfinding with a pluggable heuristic
- A raw OpenStreetMap XML parser (via pugixml)
- ID compression for sparse 64-bit OSM node IDs → dense indices
- The Haversine formula as an admissible geographic A\* heuristic
- GeoJSON export, visualized on a real Leaflet.js map
- Google Test unit test suite
- A CLI routing application with timing/benchmark output

---

## Exact Folder Structure to Generate

```
osm-routing-engine/
├── CMakeLists.txt
├── README.md
├── .gitignore
│
├── include/
│   ├── Graph.hpp                    ← generic graph data structure
│   ├── algorithms/
│   │   └── AStar.hpp                ← A* pathfinding
│   ├── utils/
│   │   └── Timer.hpp                ← RAII benchmarking timer
│   └── osm/
│       ├── OSMParser.hpp
│       ├── Haversine.hpp
│       ├── IDMapper.hpp
│       └── GeoJSONExporter.hpp
│
├── src/
│   └── osm/
│       ├── OSMParser.cpp
│       └── GeoJSONExporter.cpp
│
├── apps/
│   ├── CMakeLists.txt
│   └── routing/
│       └── main_routing.cpp
│
├── data/
│   ├── sample.osm                   ← small synthetic OSM XML
│   └── README_DATA.md               ← instructions for downloading real OSM data
│
├── tests/
│   ├── CMakeLists.txt
│   └── osm/
│       ├── test_graph.cpp
│       ├── test_idmapper.cpp
│       ├── test_haversine.cpp
│       ├── test_parser.cpp
│       └── test_routing.cpp
│
└── visualizer/
    ├── map.html                     ← Leaflet.js map
    └── map.js
```

---

## File-by-File Specification

---

### 1. `CMakeLists.txt` (Root)

```cmake
cmake_minimum_required(VERSION 3.15)
project(OSMRoutingEngine VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Compiler flags
add_compile_options(-Wall -Wextra -O2)

# Fetch pugixml for OSM XML parsing — no system install needed
include(FetchContent)
FetchContent_Declare(
    pugixml
    GIT_REPOSITORY https://github.com/zeux/pugixml.git
    GIT_TAG        v1.13
)
FetchContent_MakeAvailable(pugixml)

# Routing application
add_subdirectory(apps)

# Tests — see tests/osm/CMakeLists.txt for how gtest itself is fetched
enable_testing()
add_subdirectory(tests/osm)
```

---

### 1b. `tests/osm/CMakeLists.txt`

#### Why This File Needs Its Own FetchContent Block
GoogleTest is NOT assumed to be pre-installed. Exactly like pugixml above,
it's fetched and built from source via `FetchContent` — no `apt install
libgtest-dev` required on the dev machine.

```cmake
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

foreach(test_file
    test_graph
    test_idmapper
    test_haversine
    test_parser
    test_routing
)
    add_executable(${test_file} ${test_file}.cpp)
    target_include_directories(${test_file} PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/osm
    )
    target_link_libraries(${test_file} GTest::gtest_main pugixml)
    add_test(NAME ${test_file} COMMAND ${test_file})
endforeach()
```

`pugixml` is linked into the parser test because `test_parser.cpp` exercises
`OSMParser`, which depends on it directly. Run `ctest` from the build
directory to discover and run all five test binaries.

---

### 2. `include/Graph.hpp`

### Purpose
A small, generic, templated graph used internally by this project to hold the
parsed road network. This is the only data structure the rest of the pipeline
builds on top of.

### Requirements
- Templated on `<typename NodeType, typename WeightType = double>`
- Internal `struct Edge { NodeType to; WeightType weight; }`
- `unordered_map<NodeType, vector<Edge>>` as the core adjacency list
- Boolean flag: `directed` (defaults to constructing both directions unless
  the caller explicitly adds a one-way edge)
- Methods:
  - `void addNode(NodeType u)`
  - `void addEdge(NodeType u, NodeType v, WeightType w = 1, bool bidirectional = true)`
  - `bool hasNode(NodeType u) const`
  - `bool hasEdge(NodeType u, NodeType v) const`
  - `const vector<Edge>& neighbors(NodeType u) const`
  - `int nodeCount() const`
  - `int edgeCount() const`
  - `vector<NodeType> getAllNodes() const`
- Every method must have a comment explaining what it does, its time
  complexity, and any edge cases handled
- This project only ever instantiates `Graph<int, double>` (dense integer
  node IDs, kilometer-distance weights), but the class itself stays generic

---

### 3. `include/algorithms/AStar.hpp`

### Purpose
Generic A\* pathfinding over the `Graph<NodeType, WeightType>` above, with a
pluggable heuristic. Used by the routing pipeline with a Haversine heuristic.

### Requirements
- Heuristic as `std::function<double(NodeType, NodeType)>` parameter
- `struct AStarResult { std::vector<NodeType> path; int nodesVisited; }`
- `AStarResult astar(Graph<NodeType, WeightType>&, NodeType src, NodeType dst, Heuristic h)`
  - Returns empty `path` if destination is unreachable
  - `nodesVisited` counts how many nodes were popped from the open set —
    used later to compare A\* efficiency against a plain Dijkstra-style
    expansion (no heuristic)
- Uses `priority_queue` with `f(n) = g(n) + h(n)`, min-heap via `greater<>`
- Must include the "stale entry" optimization: skip a popped entry if a
  cheaper path to that node was already finalized
- Comments must explain:
  - The f(n) = g(n) + h(n) formula in detail
  - What an admissible heuristic means and WHY it guarantees an optimal path
  - WHY a heuristic that never overestimates true cost keeps A\* correct

---

### 4. `include/utils/Timer.hpp`

### Requirements
- Simple RAII timer class using `std::chrono`
- `Timer t("Parsing")` → prints elapsed time on destruction
- Also provide an `elapsed_ms()` method for programmatic access (used to
  print the stage-by-stage timing in the routing app's output)

---

### 5. `include/osm/IDMapper.hpp`

### Purpose
Bidirectional mapping between sparse 64-bit OSM IDs and dense 0-indexed integers.
This is the memory optimization at the heart of the OSM parser.

### Why This Exists — Comment This Thoroughly

```cpp
/**
 * @file IDMapper.hpp
 * @brief Compresses sparse OSM node IDs to dense array indices.
 *
 * THE PROBLEM:
 * OSM node IDs are 64-bit integers assigned globally and are very sparse.
 * Example IDs: 4294967296, 7823641092, 9000000001
 * If used directly as array indices: array[9000000001] would require
 * ~72 GB of memory for a single array. Completely infeasible.
 *
 * THE SOLUTION:
 * As we encounter OSM IDs during parsing, we assign them sequential
 * dense indices: 0, 1, 2, 3...
 * We maintain two maps:
 *   osm_to_dense: long long → int   (for lookup during parsing)
 *   dense_to_osm: int → long long   (for output/debugging)
 *
 * RESULT:
 * A city with 500,000 nodes uses indices 0-499,999.
 * Memory: O(N) instead of O(max_osm_id). Cache-friendly adjacency list.
 *
 * ANALOGY:
 * Like a student roll number system — students have unique national IDs
 * (sparse, huge) but within a class they get roll numbers 1, 2, 3...
 * (dense, small). You map between them as needed.
 */
```

### Class Interface

```cpp
namespace osm {

class IDMapper {
    std::unordered_map<long long, int> osm_to_dense_;
    std::vector<long long>             dense_to_osm_;
    int                                next_id_ = 0;

public:
    /**
     * @brief Get or create dense ID for an OSM ID.
     *
     * If osm_id seen before: return existing dense ID.
     * If new: assign next available dense ID, store mapping, return it.
     *
     * Time complexity: O(1) average (unordered_map lookup/insert)
     */
    int getOrCreate(long long osm_id);

    /**
     * @brief Look up dense ID for existing OSM ID.
     * @throws std::out_of_range if osm_id not registered
     */
    int getDense(long long osm_id) const;

    /**
     * @brief Look up original OSM ID from dense ID.
     * @throws std::out_of_range if dense_id out of range
     */
    long long getOSM(int dense_id) const;

    /** @brief Total number of mapped nodes */
    int size() const;

    /** @brief Check if an OSM ID has been registered */
    bool contains(long long osm_id) const;
};

} // namespace osm
```

---

### 6. `include/osm/Haversine.hpp`

### Purpose
Compute great-circle distance between two geographic coordinates.
Used as the A\* heuristic AND for computing edge weights during parsing.

### The Math — Comment Every Step

```cpp
/**
 * @file Haversine.hpp
 * @brief Great-circle distance between two lat/lon points.
 *
 * WHY NOT EUCLIDEAN (Pythagorean) DISTANCE?
 * On small scales (< 1km), Euclidean is fine.
 * On larger scales, the Earth's curvature matters significantly.
 * Example: Straight-line distance NYC to London is ~5,570 km Euclidean
 * but the actual flying distance (great circle) is ~5,540 km.
 * For city-scale routing, Haversine gives accurate edge weights.
 *
 * THE FORMULA:
 *
 *   a = sin²(Δlat/2) + cos(lat1) × cos(lat2) × sin²(Δlon/2)
 *   c = 2 × arcsin(√a)
 *   d = R × c
 *
 * Where R = 6371.0 km (Earth's mean radius)
 *
 * WHY IT'S ADMISSIBLE AS A* HEURISTIC:
 * The Haversine distance is the SHORTEST possible path between two
 * points on Earth's surface (great circle). Any road path will be
 * >= this distance. Therefore it never overestimates → admissible.
 * Admissible heuristic → A* is guaranteed to find optimal path.
 */
```

### Interface

```cpp
namespace osm {

/**
 * @brief Stores geographic data for a single OSM node.
 *
 * An OSM <node> element contains a unique ID, latitude, and longitude.
 * Example XML: <node id="123456" lat="22.3149" lon="87.3105"/>
 */
struct GeoNode {
    long long osm_id;   // Original 64-bit OSM ID (NOT used as array index)
    double    lat;      // Latitude in decimal degrees
    double    lon;      // Longitude in decimal degrees
};

namespace haversine {

constexpr double EARTH_RADIUS_KM = 6371.0;
constexpr double DEG_TO_RAD      = M_PI / 180.0;

/**
 * @brief Compute Haversine distance between two coordinate pairs.
 *
 * @param lat1, lon1  First point (decimal degrees)
 * @param lat2, lon2  Second point (decimal degrees)
 * @return Distance in kilometers
 *
 * Time complexity: O(1) — fixed number of trig operations
 */
double distance(double lat1, double lon1,
                double lat2, double lon2);

/**
 * @brief Overload accepting GeoNode structs directly.
 * Convenience wrapper for use in parser and A* heuristic.
 */
double distance(const GeoNode& a, const GeoNode& b);

} // namespace haversine

} // namespace osm
```

### Implementation Notes

```cpp
double haversine::distance(double lat1, double lon1,
                           double lat2, double lon2) {
    // Step 1: Convert degrees to radians
    // WHY: std::sin, std::cos work in radians, not degrees
    double phi1 = lat1 * DEG_TO_RAD;
    double phi2 = lat2 * DEG_TO_RAD;

    // Step 2: Compute deltas
    double dphi    = (lat2 - lat1) * DEG_TO_RAD;
    double dlambda = (lon2 - lon1) * DEG_TO_RAD;

    // Step 3: Haversine formula
    // WHY sin²(x/2): This is the haversine function hav(θ) = sin²(θ/2)
    // It avoids numerical instability near antipodal points
    double a = std::sin(dphi/2)    * std::sin(dphi/2) +
               std::cos(phi1)      * std::cos(phi2) *
               std::sin(dlambda/2) * std::sin(dlambda/2);

    // Step 4: Central angle
    double c = 2.0 * std::asin(std::sqrt(a));

    // Step 5: Arc length
    return EARTH_RADIUS_KM * c;
}
```

---

### 7. `include/osm/OSMParser.hpp` (+ `src/osm/OSMParser.cpp`)

### Purpose
Parse raw `.osm` XML files (OpenStreetMap format) into this project's own
`Graph<int, double>` class (File 2 above).

### Key Challenge to Solve
OSM node IDs are sparse 64-bit integers (e.g., 4294967296, 7823641092).
You CANNOT use these directly as array indices — it would require terabytes
of memory. You must compress them to dense 0-indexed integers using IDMapper.

### Dependencies (all internal to this repo)
- `pugixml` for XML parsing
- `include/Graph.hpp` — builds the `Graph<int, double>`
- `include/osm/IDMapper.hpp` — ID compression
- `include/osm/Haversine.hpp` — edge weight computation

### Structs to Define

```cpp
// GeoNode is defined in Haversine.hpp and reused here
```

### Class Interface

```cpp
namespace osm {

class OSMParser {
public:
    /**
     * @brief Parse an .osm XML file and build a Graph.
     *
     * Steps performed internally:
     *   1. Load XML with pugixml
     *   2. Extract all <node> elements → store in node_map
     *   3. Extract all <way> elements with highway tag → create edges
     *   4. For each way: compute Haversine distance between consecutive nodes
     *   5. Compress OSM IDs → dense indices via IDMapper
     *   6. Build Graph<int, double> with dense indices as NodeType
     *
     * @param filepath  Path to .osm file
     * @param graph     Output graph (will be cleared and rebuilt)
     * @param nodes     Output vector of GeoNodes (index = dense ID)
     * @param mapper    Output IDMapper (for converting osm_id ↔ dense_id)
     *
     * @throws std::runtime_error if file not found or XML malformed
     * @throws std::runtime_error if no highway ways found in file
     *
     * Time complexity: O(N + E) where N = nodes, E = way segments
     */
    static void parse(
        const std::string&        filepath,
        Graph<int, double>&       graph,
        std::vector<GeoNode>&     nodes,
        IDMapper&                 mapper
    );

private:
    /**
     * @brief Check if a <way> element represents a road.
     *
     * OSM ways include roads, rivers, buildings, etc.
     * Only highway ways should become graph edges.
     * Check for: <tag k="highway" v="..."/>
     */
    static bool isHighway(const pugi::xml_node& way);

    /**
     * @brief Check if a highway is bidirectional (two-way road).
     *
     * Look for: <tag k="oneway" v="yes"/>
     * Most roads are bidirectional unless tagged oneway.
     */
    static bool isOneway(const pugi::xml_node& way);
};

} // namespace osm
```

### Parsing Strategy
Use a TWO-PASS strategy:
  - Pass 1: collect all `<node>` elements into a temporary node_map
    (osm_id → lat/lon)
  - Pass 2: process `<way>` elements, using node_map to resolve coordinates,
    compress IDs via IDMapper, compute Haversine edge weights, and add
    edges to the graph

### Comments Required

Every non-trivial block must explain WHY:

```cpp
// WHY we skip ways without highway tag:
// OSM ways include rivers, building outlines, coastlines, etc.
// We only want drivable/walkable roads for routing.
// The highway tag is the OSM standard for road classification.

// WHY we use pugi::xml_document and not std::ifstream:
// .osm files are XML, not plain text. pugixml gives us proper
// DOM traversal with O(n) parsing, handling nested tags correctly.

// WHY we compute Haversine between consecutive way nodes:
// A way like "Main Street" is a sequence of nodes: [A, B, C, D]
// Each consecutive pair (A-B, B-C, C-D) becomes a graph edge.
// Distance = Haversine(A.lat, A.lon, B.lat, B.lon)
```

---

### 8. `include/osm/GeoJSONExporter.hpp` (+ `src/osm/GeoJSONExporter.cpp`)

### Purpose
Convert a path (vector of dense node IDs) into a GeoJSON LineString string
that can be visualized on geojson.io or this project's own Leaflet.js map.

### Why GeoJSON

```cpp
/**
 * @file GeoJSONExporter.hpp
 * @brief Serializes routing path to GeoJSON LineString format.
 *
 * WHY GEOJSON?
 * GeoJSON is the universal standard for geographic data on the web.
 * Supported natively by: Leaflet.js, Mapbox, Google Maps API,
 * geojson.io, QGIS, and every modern mapping tool.
 *
 * Output format:
 * {
 *   "type": "FeatureCollection",
 *   "features": [{
 *     "type": "Feature",
 *     "geometry": {
 *       "type": "LineString",
 *       "coordinates": [
 *         [87.3105, 22.3149],   ← [longitude, latitude] (GeoJSON order!)
 *         [87.3112, 22.3155],
 *         ...
 *       ]
 *     },
 *     "properties": {
 *       "total_distance_km": 2.34,
 *       "node_count": 47
 *     }
 *   }]
 * }
 *
 * CRITICAL: GeoJSON uses [longitude, latitude] order — NOT [lat, lon].
 * This is a common bug. Always write [lon, lat] in coordinates array.
 */
```

### Interface

```cpp
namespace osm {

class GeoJSONExporter {
public:
    /**
     * @brief Convert path of dense node IDs to GeoJSON string.
     *
     * @param path    Sequence of dense node IDs from A* output
     * @param nodes   GeoNode vector (index = dense ID) for coordinate lookup
     * @return        GeoJSON FeatureCollection string
     *
     * @throws std::invalid_argument if path is empty
     * @throws std::out_of_range if any node ID not in nodes vector
     */
    static std::string toGeoJSON(
        const std::vector<int>&       path,
        const std::vector<GeoNode>&   nodes
    );

    /**
     * @brief Write GeoJSON directly to file.
     *
     * @param path      Routing path
     * @param nodes     Node coordinate lookup
     * @param filename  Output .geojson file path
     */
    static void toFile(
        const std::vector<int>&       path,
        const std::vector<GeoNode>&   nodes,
        const std::string&            filename
    );

    /**
     * @brief Compute total path distance in kilometers.
     *
     * Sums Haversine distances between consecutive path nodes.
     * Used to populate the "total_distance_km" property in output.
     */
    static double totalDistance(
        const std::vector<int>&       path,
        const std::vector<GeoNode>&   nodes
    );
};

} // namespace osm
```

---

### 9. `apps/CMakeLists.txt`

```cmake
# OSM Routing Application
add_executable(osm_router routing/main_routing.cpp)

target_include_directories(osm_router PRIVATE
    ${CMAKE_SOURCE_DIR}/include      # Graph, AStar, Timer (this repo)
    ${CMAKE_SOURCE_DIR}/include/osm  # OSM-specific headers
)

target_link_libraries(osm_router
    pugixml                          # XML parsing
)

target_compile_options(osm_router PRIVATE -Wall -Wextra -O2)
```

---

### 10. `apps/routing/main_routing.cpp`

### Purpose
The main entry point for the OSM routing application. Demonstrates the full
pipeline: parse → map → route → export → visualize.

### Required Sections

```cpp
/**
 * @file main_routing.cpp
 * @brief OSM Routing Engine — Full Pipeline Demo
 *
 * Pipeline:
 *   1. Parse .osm XML file
 *   2. Build Graph<int, double> with Haversine edge weights
 *   3. Accept source and destination OSM node IDs from CLI args
 *   4. Convert to dense IDs via IDMapper
 *   5. Run A* with Haversine heuristic
 *   6. Reconstruct path
 *   7. Export to GeoJSON file
 *   8. Print stats: distance, nodes visited, time taken
 */

int main(int argc, char* argv[]) {
    // Usage: ./osm_router <osm_file> <source_osm_id> <dest_osm_id>
    // Example: ./osm_router data/kharagpur.osm 123456789 987654321
}
```

### Required Output (print to stdout)

```
═══════════════════════════════════════════
  OSM Routing Engine
═══════════════════════════════════════════
[1/5] Parsing OSM file: data/kharagpur.osm
      Nodes parsed:     52,341
      Ways parsed:      8,127
      Graph edges:      18,943
      Parse time:       234 ms

[2/5] Locating nodes...
      Source:      OSM ID 123456789 → Dense ID 4821
      Destination: OSM ID 987654321 → Dense ID 31902

[3/5] Running A* Search...
      Nodes visited:    1,247  (out of 52,341 total)
      Unguided search would visit: ~14,830  (estimated)
      Speedup factor:   ~11.9x

[4/5] Path found!
      Total distance:   3.47 km
      Node count:       89 waypoints

[5/5] Exporting GeoJSON...
      Output file: output/route.geojson
      → Open at https://geojson.io to visualize

═══════════════════════════════════════════
  Done in 267 ms total
═══════════════════════════════════════════
```

### A\* Heuristic Integration

```cpp
// Connect Haversine to the A* heuristic interface (File 3 above).
// AStar.hpp accepts: std::function<double(int, int)> heuristic
//
// We create a lambda that captures the nodes vector:
auto heuristic = [&nodes](int a, int b) -> double {
    return osm::haversine::distance(nodes[a], nodes[b]);
};

// Pass to this repo's own A* implementation
auto result = astar(graph, src_dense, dst_dense, heuristic);
```

### Error Handling
- File not found → descriptive error message + exit 1
- Source/dest OSM ID not in graph → error with a tip about highway ways
- No path found → "nodes may be in disconnected segments"

---

### 11. `data/sample.osm`

Generate a **small synthetic OSM XML file** with:
- 8–10 nodes with realistic lat/lon coordinates
  (use IIT Kharagpur area: lat ~22.31, lon ~87.31)
- 3–4 ways connecting the nodes
- Proper OSM XML structure with namespace

```xml
<?xml version="1.0" encoding="UTF-8"?>
<osm version="0.6">
  <!-- Nodes: geographic points -->
  <node id="1001" lat="22.3149" lon="87.3105"/>
  <node id="1002" lat="22.3155" lon="87.3112"/>
  <!-- ... more nodes -->

  <!-- Way: a road connecting nodes in sequence -->
  <way id="2001">
    <nd ref="1001"/>
    <nd ref="1002"/>
    <tag k="highway" v="residential"/>
    <tag k="name" v="Main Avenue"/>
  </way>
  <!-- ... more ways -->
</osm>
```

Make sure the sample has:
- At least one oneway road (for directed edge demo)
- At least one disconnected node (to test unreachable path handling)
- Enough connectivity that A\* can find a multi-hop path

---

### 12. `tests/osm/test_graph.cpp`

```cpp
// TC1: addNode + hasNode
TEST(Graph, AddAndHasNode) {
    Graph<int,double> g;
    g.addNode(1);
    EXPECT_TRUE(g.hasNode(1));
    EXPECT_FALSE(g.hasNode(2));
}

// TC2: addEdge creates bidirectional edge by default
TEST(Graph, AddEdgeBidirectional) {
    Graph<int,double> g;
    g.addEdge(1, 2, 5.0);
    EXPECT_TRUE(g.hasEdge(1, 2));
    EXPECT_TRUE(g.hasEdge(2, 1));
}

// TC3: addEdge with bidirectional=false creates a one-way edge
TEST(Graph, AddEdgeOneway) {
    Graph<int,double> g;
    g.addEdge(1, 2, 5.0, /*bidirectional=*/false);
    EXPECT_TRUE(g.hasEdge(1, 2));
    EXPECT_FALSE(g.hasEdge(2, 1));
}

// TC4: nodeCount and edgeCount track correctly
TEST(Graph, CountsAreCorrect) {
    Graph<int,double> g;
    g.addEdge(1, 2, 1.0);
    g.addEdge(2, 3, 1.0);
    EXPECT_EQ(g.nodeCount(), 3);
    EXPECT_EQ(g.edgeCount(), 4);  // 2 bidirectional edges = 4 directed entries
}
```

---

### 13. `tests/osm/test_idmapper.cpp`

```cpp
// TC1: First ID gets dense ID 0
TEST(IDMapper, FirstIDIsZero) {
    IDMapper m;
    EXPECT_EQ(m.getOrCreate(9999999999LL), 0);
}

// TC2: Same OSM ID always returns same dense ID
TEST(IDMapper, SameIDReturnsSameDense) {
    IDMapper m;
    int first  = m.getOrCreate(123456789LL);
    int second = m.getOrCreate(123456789LL);
    EXPECT_EQ(first, second);
}

// TC3: Different OSM IDs get different dense IDs
TEST(IDMapper, DifferentIDsGetDifferentDense) {
    IDMapper m;
    int a = m.getOrCreate(111LL);
    int b = m.getOrCreate(222LL);
    EXPECT_NE(a, b);
}

// TC4: Round-trip conversion
TEST(IDMapper, RoundTrip) {
    IDMapper m;
    long long original = 4294967296LL;
    int dense = m.getOrCreate(original);
    EXPECT_EQ(m.getOSM(dense), original);
}

// TC5: Size tracks correctly
TEST(IDMapper, SizeTracksCorrectly) {
    IDMapper m;
    m.getOrCreate(1LL);
    m.getOrCreate(2LL);
    m.getOrCreate(1LL);  // duplicate
    EXPECT_EQ(m.size(), 2);
}
```

---

### 14. `tests/osm/test_haversine.cpp`

```cpp
// TC1: Known distance — London to Paris ~341 km
TEST(Haversine, LondonToParis) {
    double d = haversine::distance(51.5074, -0.1278, 48.8566, 2.3522);
    EXPECT_NEAR(d, 341.0, 5.0);  // within 5 km
}

// TC2: Same point → distance is 0
TEST(Haversine, SamePoint) {
    double d = haversine::distance(22.3149, 87.3105, 22.3149, 87.3105);
    EXPECT_DOUBLE_EQ(d, 0.0);
}

// TC3: Distance is symmetric
TEST(Haversine, IsSymmetric) {
    double d1 = haversine::distance(22.3149, 87.3105, 22.3200, 87.3150);
    double d2 = haversine::distance(22.3200, 87.3150, 22.3149, 87.3105);
    EXPECT_DOUBLE_EQ(d1, d2);
}

// TC4: Distance is always non-negative
TEST(Haversine, AlwaysNonNegative) {
    EXPECT_GE(haversine::distance(0, 0, -10, -10), 0.0);
}

// TC5: Short campus-scale distance (< 1 km) is reasonable
TEST(Haversine, CampusScaleDistance) {
    // Two points ~500m apart on KGP campus
    double d = haversine::distance(22.3149, 87.3105, 22.3194, 87.3098);
    EXPECT_GT(d, 0.4);
    EXPECT_LT(d, 0.7);
}
```

---

### 15. `tests/osm/test_parser.cpp`

```cpp
// TC1: Parse valid sample.osm
TEST(OSMParser, ParsesValidFile) {
    // Load sample.osm, verify node count, edge count
}

// TC2: File not found throws
TEST(OSMParser, ThrowsOnMissingFile) {
    EXPECT_THROW(OSMParser::parse("nonexistent.osm", ...), std::runtime_error);
}

// TC3: All nodes have valid coordinates
TEST(OSMParser, AllNodesHaveValidCoordinates) {
    // lat in [-90, 90], lon in [-180, 180]
}

// TC4: Only highway ways become edges
TEST(OSMParser, OnlyHighwayWaysAreEdges) {
    // A way without highway tag should not add edges
}

// TC5: Oneway roads create directed edges only
TEST(OSMParser, OnewayCreatesDirectedEdge) {
    // oneway=yes way: edge A→B exists, B→A does not
}

// TC6: Edge weights are positive
TEST(OSMParser, EdgeWeightsArePositive) {
    // All Haversine distances must be > 0
}
```

---

### 16. `tests/osm/test_routing.cpp`

```cpp
// TC1: Route found between connected nodes
TEST(Routing, FindsPathBetweenConnectedNodes) {
    // Parse sample.osm, run A*, expect non-empty path
}

// TC2: Route returns empty for unreachable destination
TEST(Routing, EmptyPathForUnreachable) {
    // Parse sample.osm with disconnected node, expect empty path
}

// TC3: Path starts at source and ends at destination
TEST(Routing, PathStartsAndEndsCorrectly) {
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    EXPECT_EQ(result.path.front(), src_dense);
    EXPECT_EQ(result.path.back(),  dst_dense);
}

// TC4: Path is valid (each consecutive pair shares an edge)
TEST(Routing, PathIsValid) {
    for (int i = 0; i < path.size()-1; i++)
        EXPECT_TRUE(graph.hasEdge(path[i], path[i+1]));
}

// TC5: Total distance is positive
TEST(Routing, TotalDistanceIsPositive) {
    double d = GeoJSONExporter::totalDistance(path, nodes);
    EXPECT_GT(d, 0.0);
}
```

---

### 17. `visualizer/map.html` + `visualizer/map.js`

### map.html Requirements

```html
<!DOCTYPE html>
<html>
<head>
    <!-- Leaflet.js from CDN — no local install needed -->
    <link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
    <script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
</head>
<body>
    <!-- Full-screen map div -->
    <div id="map" style="width:100%; height:100vh;"></div>

    <!-- Control panel (overlay) -->
    <div id="controls">
        <input type="file" id="geojson-upload" accept=".geojson"/>
        <span id="stats"></span>  <!-- Shows distance + node count -->
    </div>

    <script src="map.js"></script>
</body>
</html>
```

### map.js Requirements

```javascript
// Initialize Leaflet map centered on IIT Kharagpur
const map = L.map('map').setView([22.3149, 87.3105], 15);

// OpenStreetMap tile layer (free, no API key needed)
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png').addTo(map);

// Load GeoJSON file dropped/uploaded by user
// Draw route as red polyline on map
// Show popup with: total distance, node count
// Fit map bounds to route automatically
```

Requirements:
- Map centered on IIT KGP (lat 22.3149, lon 87.3105), zoom 15
- OpenStreetMap tile layer (no API key needed)
- File upload input for `.geojson` files
- Route drawn as red polyline (weight 4, opacity 0.8)
- Auto-fit bounds to route
- Popup showing distance and waypoint count

---

### 18. `README.md`

```markdown
# OSM Routing Engine

### Overview
A standalone C++17 routing pipeline that parses raw OpenStreetMap data and
finds the shortest path between two points using A* with a geographic
(Haversine) heuristic.

### Pipeline
.osm file → OSMParser → Graph<int,double> → A* (Haversine) → GeoJSON → Leaflet map

### Getting Real OSM Data
\`\`\`bash
# Install osmnx (Python)
pip install osmnx

# Download IIT Kharagpur road network
python3 -c "
import osmnx as ox
G = ox.graph_from_place('IIT Kharagpur, India', network_type='drive')
ox.save_graphml(G, 'data/kharagpur.osm')
"
\`\`\`

### Build & Usage
\`\`\`bash
# Build
cmake -B build && cmake --build build

# Run routing (replace IDs with real OSM node IDs from your .osm file)
./build/apps/osm_router data/sample.osm 1001 1008

# View result
# Open visualizer/map.html in browser
# Upload the generated output/route.geojson
\`\`\`

### Interview Talking Points
- **Dirty data handling**: Parsed raw XML, handled missing tags and disconnected segments
- **Memory optimization**: Compressed 64-bit OSM IDs to dense indices (O(N) vs O(max_id))
- **Applied math**: Implemented Haversine formula as admissible A* heuristic
- **Full pipeline**: XML in → map visualization out, zero manual steps
```

Also include in the README:
- Prerequisites: C++17, CMake, pugixml (fetched automatically), a browser for the visualizer
- Build instructions (CMake commands)
- Algorithm/complexity notes for A\* and the ID compression
- Section: "What I Learned" — for CV/interview context

---

## Code Quality Requirements

1. **C++17** — structured bindings, `std::optional`, `std::string_view` where appropriate
2. **namespace osm** — all OSM-specific code lives in `osm::` namespace; `Graph`,
   `astar`, and `Timer` stay in the global namespace as generic reusable utilities
3. **No raw owning pointers** — use RAII throughout
4. **const correctness** — all read-only methods and parameters marked const
5. **No using namespace std** in headers
6. **Zero warnings** with `-Wall -Wextra -O2`
7. **Every WHY comment** — explain design decisions, not just what the code does
8. **Template definitions in headers** — `Graph` and `astar` are templates, so
   their full definitions live in the `.hpp` files (no separate `.cpp`)

---

## What NOT to Generate

- Do NOT use global variables
- Do NOT use `#define` for constants — use `constexpr`
- Do NOT skip error handling — every file I/O must handle exceptions
- Do NOT reference, import, or copy code from any other repository or project

---

## Final Deliverable Checklist

Before finishing, verify:
- [ ] `cmake --build build` succeeds with zero errors and zero warnings
- [ ] `Graph<int,double>` and `astar()` are fully implemented in this repo
- [ ] `./build/apps/osm_router data/sample.osm 1001 1008` runs and produces output
- [ ] `output/route.geojson` is valid GeoJSON (verify at geojson.io)
- [ ] All 25+ tests pass (graph, IDMapper, Haversine, parser, routing)
- [ ] `ctest` (from the build directory) discovers and runs all 5 test binaries
- [ ] Haversine tests verify London-Paris distance within 5km
- [ ] IDMapper round-trip test passes
- [ ] map.html loads route.geojson and displays on Leaflet map
- [ ] README has correct build + run instructions
- [ ] No code copied or referenced from any other project
