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
