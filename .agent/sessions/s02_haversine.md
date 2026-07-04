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
