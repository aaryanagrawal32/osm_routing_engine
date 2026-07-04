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
