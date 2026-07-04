# OSM Routing Engine — Session Prompt Files
# Save each section as a separate file in .agent/sessions/

# IMPORTANT: This is a STANDALONE repo (osm-routing-engine).
# Build everything from scratch in this repo, including a small generic
# Graph<int,double> class and an A* search implementation.
# Do not reference, import, or depend on any other codebase or repository.

# ═══════════════════════════════════════════════════════════════════
# s01_setup_idmapper.md
# ═══════════════════════════════════════════════════════════════════

## Session 01 — Project Setup + IDMapper

Before starting:
- Read `.agent/prompt.md` fully — especially the CRITICAL section at top
- Read `.agent/spec.md` Steps 1.1 and 1.2 for concepts and criteria
- This is a NEW standalone repo, built entirely from scratch

Task:
Create the complete folder structure and implement IDMapper.

Files to create:
  - CMakeLists.txt (root — include pugixml FetchContent as specified)
  - apps/CMakeLists.txt
  - tests/osm/CMakeLists.txt
  - README.md (placeholder)
  - .gitignore
  - data/sample.osm (synthetic OSM XML as specified in prompt)
  - include/osm/IDMapper.hpp (full implementation)
  - tests/osm/test_idmapper.cpp (all 5 test cases from prompt)

IDMapper requirements from prompt.md:
  - osm_to_dense_: unordered_map<long long, int>
  - dense_to_osm_: vector<long long>
  - getOrCreate(long long) → int (idempotent)
  - getDense(long long) → int (throws if not found)
  - getOSM(int) → long long (throws if out of range)
  - size(), contains() methods
  - Full WHY comment block explaining the memory problem this solves

Verify: cmake builds, all 5 IDMapper tests pass.

Stop here. Do not implement OSMParser or Haversine yet.


# ═══════════════════════════════════════════════════════════════════
# s02_haversine.md
# ═══════════════════════════════════════════════════════════════════

## Session 02 — Haversine Formula

Before starting:
- Read `.agent/prompt.md` — section "include/osm/Haversine.hpp"
- Read `.agent/spec.md` Step 2.1 for the formula derivation and test values
- Session 01 (IDMapper) is complete with all tests passing

Task:
Implement ONLY `include/osm/Haversine.hpp` and its test file.

Files to create:
  - include/osm/Haversine.hpp
  - tests/osm/test_haversine.cpp (all 5 test cases from prompt)

Requirements:
  - namespace osm::haversine
  - EARTH_RADIUS_KM = 6371.0 and DEG_TO_RAD constants
  - distance(lat1, lon1, lat2, lon2) → double (kilometers)
  - distance(GeoNode&, GeoNode&) → double (overload)
  - GeoNode struct defined here: { long long osm_id; double lat; double lon; }
  - Full WHY comment block explaining why not Euclidean
  - Step-by-step comments matching the 5-step formula in spec.md

Test verification values (must pass within tolerance):
  - London to Paris: ~341 km (within 5 km)
  - Same point: exactly 0.0
  - Symmetric: dist(A,B) == dist(B,A)
  - Always non-negative

Verify: all 5 Haversine tests pass.

Stop here. Do not implement OSMParser yet.


# ═══════════════════════════════════════════════════════════════════
# s03_osmparser.md
# ═══════════════════════════════════════════════════════════════════

## Session 03 — OSM Parser

Before starting:
- Read `.agent/prompt.md` — section "include/osm/OSMParser.hpp"
- Read `.agent/spec.md` Step 1.3 for the two-pass strategy and highway tags
- IDMapper and Haversine from Sessions 01-02 are complete

Task:
Implement the generic Graph class this project runs on, then OSMParser on
top of it.

Files to create:
  - include/Graph.hpp (generic Graph<NodeType,WeightType>, full implementation)
  - tests/osm/test_graph.cpp (all 4 test cases from prompt)
  - include/osm/OSMParser.hpp
  - src/osm/OSMParser.cpp (implementation)
  - tests/osm/test_parser.cpp (all 6 test cases from prompt)

Graph requirements:
  - unordered_map<NodeType, vector<Edge>> adjacency list
  - addNode, addEdge(u, v, weight, bidirectional = true), hasNode, hasEdge,
    neighbors, nodeCount, edgeCount, getAllNodes
  - addEdge's bidirectional flag must control one-way vs two-way edges —
    this is what OSMParser needs to handle oneway roads correctly

Requirements:
  - Uses pugixml for XML parsing
  - TWO-PASS strategy (spec.md Step 1.3):
    Pass 1: collect all <node> elements into node_map
    Pass 2: process <way> elements using node_map for coordinates
  - isHighway() checks for valid highway tag values (list in spec.md)
  - isOneway() checks for oneway=yes tag
  - Haversine distance used for edge weights
  - IDMapper used for node ID compression
  - Builds Graph<int, double> (from include/Graph.hpp above) as output
  - All WHY comments from prompt.md specification
  - Throws std::runtime_error for missing file or no highways found

Test requirements:
  - Graph: addEdge bidirectional/one-way behavior, node/edge counts correct
  - Parse data/sample.osm without exception
  - Correct node and edge counts
  - Oneway roads: directed edges only
  - Missing node refs: skipped gracefully
  - Non-highway ways: not added as edges
  - All edge weights > 0

Verify: all 4 Graph tests and all 6 parser tests pass on data/sample.osm.

Stop here. Do not implement GeoJSONExporter or main_routing yet.


# ═══════════════════════════════════════════════════════════════════
# s04_astar_integration.md
# ═══════════════════════════════════════════════════════════════════

## Session 04 — A* Integration + GeoJSON Exporter

Before starting:
- Read `.agent/prompt.md` — sections for GeoJSONExporter.hpp and
  apps/routing/main_routing.cpp
- Read `.agent/spec.md` Steps 2.2 and 3.1 for integration and GeoJSON
- OSMParser from Session 03 is complete and tested

Task:
Implement A* algorithm (self-contained in this repo) and GeoJSON exporter.

Files to create:
  - include/algorithms/AStar.hpp (built from scratch in this repo)
  - include/osm/GeoJSONExporter.hpp
  - src/osm/GeoJSONExporter.cpp

A* Requirements:
  - struct AStarResult { vector<int> path; int nodesVisited; }
  - astar(Graph<int,double>&, int src, int dst,
          std::function<double(int,int)> heuristic) → AStarResult
  - path is empty if no path exists
  - nodesVisited counts nodes popped/expanded during the search
  - Uses priority_queue with f(n) = g(n) + h(n), skips stale entries

GeoJSON Requirements:
  - toGeoJSON(vector<int> path, vector<GeoNode> nodes) → string
  - toFile(path, nodes, filename) writes to file
  - totalDistance(path, nodes) → double (sum of Haversine distances)
  - CRITICAL: coordinates in [longitude, latitude] order (NOT lat/lon)
  - Properties: total_distance_km, node_count
  - Throws std::invalid_argument for empty path

Lambda bridge pattern (include in GeoJSONExporter.cpp demo):
  auto heuristic = [&nodes](int a, int b) {
      return osm::haversine::distance(nodes[a], nodes[b]);
  };

Verify: GeoJSON output is valid JSON and displays on geojson.io


# ═══════════════════════════════════════════════════════════════════
# s05_routing_app.md
# ═══════════════════════════════════════════════════════════════════

## Session 05 — Routing Application

Before starting:
- Read `.agent/prompt.md` — section "apps/routing/main_routing.cpp"
  and the required output format
- Read `.agent/spec.md` Step 3.2 for the pipeline and error handling
- All previous sessions are complete

Task:
Implement the routing application entry point.

Files to create:
  - apps/routing/main_routing.cpp
  - output/ directory (created at runtime)

Requirements:
  - CLI: ./osm_router <osm_file> <source_osm_id> <dest_osm_id>
  - Full pipeline: parse → IDMapper → A* with Haversine → GeoJSON output
  - Exact output format from prompt.md (5-step progress display)
  - Error handling:
    * File not found → descriptive error + exit 1
    * Source/dest not in graph → error with tip about highway ways
    * No path found → "nodes may be in disconnected segments"
  - Shows A* nodes visited vs estimated Dijkstra comparison
  - Timer for each pipeline stage
  - Writes output/route.geojson

Verify:
  ./build/apps/osm_router data/sample.osm 1001 1008
  → Produces output/route.geojson
  → Paste into geojson.io → line appears on map at KGP coordinates


# ═══════════════════════════════════════════════════════════════════
# s06_tests_visualizer_readme.md
# ═══════════════════════════════════════════════════════════════════

## Session 06 — Routing Tests + Leaflet Visualizer + README

Before starting:
- Read `.agent/prompt.md` — sections for test_routing.cpp,
  visualizer/map.html, visualizer/map.js, README.md OSM section
- Read `.agent/spec.md` Steps 4.1 and 4.2
- Routing app from Session 05 is complete and produces valid GeoJSON

Task:
Complete the project with tests, visualizer, and documentation.

Files to create:
  - tests/osm/test_routing.cpp (all 5 test cases from prompt)
  - visualizer/map.html (Leaflet.js map, full-screen)
  - visualizer/map.js (load GeoJSON, draw red polyline, popup with stats)
  - data/README_DATA.md (instructions for downloading real OSM data)
  - README.md (complete — all sections from prompt.md)

Routing test requirements:
  - Connected nodes: non-empty path found
  - Unreachable node: empty path returned (no crash)
  - Path starts at src, ends at dst
  - Every consecutive pair in path shares a graph edge
  - Total distance > 0

Leaflet visualizer requirements:
  - Map centered on IIT KGP (lat 22.3149, lon 87.3105), zoom 15
  - OpenStreetMap tile layer (no API key needed)
  - File upload input for .geojson files
  - Route drawn as red polyline (weight 4, opacity 0.8)
  - Auto-fit bounds to route
  - Popup showing distance and waypoint count

Verify:
  - All OSM tests pass (25+ total across all test files)
  - map.html opens in browser and loads route.geojson correctly
  - Route appears on real map at correct geographic location
  - README has working build and run instructions
