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
