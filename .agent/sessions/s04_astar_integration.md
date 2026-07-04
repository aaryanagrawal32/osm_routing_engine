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
