# 01 — data/sample.osm

**Source file:** [data/sample.osm](../../data/sample.osm)
**Role:** A small, hand-crafted synthetic OpenStreetMap XML file used for unit testing. It covers enough scenarios (bidirectional roads, oneway roads, a disconnected node, and a multi-hop route) to validate the full parser and routing pipeline.

---

## Part 0 — OSM XML Format

An `.osm` file is an XML document with a specific schema defined by the OpenStreetMap project:

| XML Element | Purpose |
|---|---|
| `<osm version="0.6">` | Root element; declares OSM data format version |
| `<node id="..." lat="..." lon="..."/>` | A geographic point with a 64-bit ID and coordinates |
| `<way id="...">` | A sequence of nodes representing a road, river, building, etc. |
| `<nd ref="..."/>` | Inside a way — references a node ID |
| `<tag k="..." v="..."/>` | Key-value metadata. `k="highway"` = road type; `k="oneway"` = direction |

---

## Part 1 — Line-by-Line Walkthrough

```xml
<?xml version="1.0" encoding="UTF-8"?>
```
Standard XML declaration. `version="1.0"` — XML spec version. `encoding="UTF-8"` — character encoding for all text in the file.

```xml
<osm version="0.6">
```
The root element. The OSM API returns data in version `0.6` format. All parsers check for this root element; an XML file without it is not a valid OSM file.

```xml
  <node id="1001" lat="22.3149" lon="87.3105"/>
  <node id="1002" lat="22.3155" lon="87.3112"/>
  ...
  <node id="1008" lat="22.3185" lon="87.3145"/>
```
Eight highway nodes in the IIT Kharagpur area (lat ~22.31, lon ~87.31). IDs 1001–1008 are intentionally small for testing — real OSM IDs would be in the billions. Each node is parsed into a `GeoNode{id, lat, lon}` during Pass 1 of `OSMParser`.

```xml
  <node id="9999" lat="22.3200" lon="87.3200"/>
```
**Disconnected node.** Node 9999 has valid coordinates but is never referenced in any `<way>`. This tests that the parser ignores disconnected nodes (they should NOT appear in `IDMapper` or the graph), and that A* gracefully returns an empty path if asked to route to/from an unreachable node.

```xml
  <way id="2001">
    <nd ref="1001"/>
    <nd ref="1002"/>
    <nd ref="1003"/>
    <tag k="highway" v="residential"/>
    <tag k="name" v="Main Avenue"/>
  </way>
```
**Bidirectional residential road.** 3 nodes → 2 consecutive segments (1001→1002 and 1002→1003). No `oneway` tag → `isOneway()` returns false → `graph.addEdge(..., true)` → 4 directed edges total (both directions for each segment).

```xml
  <way id="2002">
    <nd ref="1003"/>
    <nd ref="1004"/>
    <nd ref="1005"/>
    <tag k="highway" v="secondary"/>
    <tag k="oneway" v="yes"/>
    <tag k="name" v="One Way Street"/>
  </way>
```
**Oneway road.** `oneway=yes` → `isOneway()` returns true → `graph.addEdge(..., false)` → only 2 directed edges (1003→1004 and 1004→1005). Tests TC5 of `test_parser.cpp`.

```xml
  <way id="2003">
    <nd ref="1005"/>
    <nd ref="1006"/>
    <nd ref="1007"/>
    <nd ref="1008"/>
    <tag k="highway" v="tertiary"/>
  </way>
```
**Bidirectional tertiary road.** 4 nodes → 3 segments → 6 directed edges.

---

## Part 2 — Resulting Graph Structure

```text
Total nodes: 8 (IDs 1001–1008, dense 0–7)
Disconnected: 9999 (NOT in graph)

Edge counts:
  Way 2001 (bidir, 2 segs) → 4 directed edges
  Way 2002 (oneway, 2 segs) → 2 directed edges
  Way 2003 (bidir, 3 segs) → 6 directed edges
  TOTAL: 12 directed edges  ← matches test_parser TC1

Path 1001 → 1008 (dense 0 → 7):
  0 → 1 → 2 → 3 → 4 → 5 → 6 → 7
  (Main Avenue → Oneway Street → Tertiary Road)
  Total distance ≈ 0.575 km
```

---

## Key Takeaways

| Design Choice | Test Covered |
|---|---|
| 8 highway nodes | TC1: `mapper.size() == 8` |
| Disconnected node 9999 | TC4: `mapper.contains(9999) == false` |
| Way 2002 oneway | TC5: `hasEdge(1003→1004)` but not `hasEdge(1004→1003)` |
| All Haversine > 0 | TC6: all edge weights are positive |
| Chain 1001→1008 | Routing tests: multi-hop path exists |
