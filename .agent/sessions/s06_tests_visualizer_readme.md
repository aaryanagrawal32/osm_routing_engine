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

Verify:
  - All OSM tests pass (25+ total across all test files)
  - map.html opens in browser and loads route.geojson correctly
  - Route appears on real map at correct geographic location
  - README has working build and run instructions
