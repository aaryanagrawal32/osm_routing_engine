# 02 — src/osm/OSMParser.cpp

**Source file:** [src/osm/OSMParser.cpp](../../src/osm/OSMParser.cpp)
**Complexity:** O(N + E) where N = nodes, E = way segments
**Role:** The full implementation of the XML parser. Reads a raw `.osm` file, extracts nodes and roads, compresses IDs, computes edge weights with Haversine, and builds the routing graph.

---

## Part 0 — Prerequisites: OSM XML Structure

An `.osm` file is an XML file with this structure:
```xml
<osm version="0.6">
  <node id="1001" lat="22.3149" lon="87.3105"/>
  <node id="1002" lat="22.3155" lon="87.3112"/>
  <way id="2001">
    <nd ref="1001"/>
    <nd ref="1002"/>
    <tag k="highway" v="residential"/>
    <tag k="oneway"  v="yes"/>
  </way>
</osm>
```
Key points:
- `<node>` elements list geographic points with IDs and coordinates.
- `<way>` elements describe sequences of nodes (e.g., a road).
- `<nd ref="..."/>` inside a way references a node's ID.
- `<tag k="highway" v="..."/>` marks the way as a routable road.

**Two-pass parsing is required** because `<way>` elements reference node IDs but the `<node>` elements with coordinates may appear anywhere in the file (before or after the ways).

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#include "OSMParser.hpp"
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <algorithm>
#include <iostream>
```
Standard includes. `<unordered_set>` is used for the set of valid highway type strings for O(1) lookup.

```cpp
static const std::unordered_set<std::string> VALID_HIGHWAY_TYPES = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service",
    "motorway_link", "trunk_link", "primary_link",
    "secondary_link", "tertiary_link", "living_street", "road"
};
```
**User-defined file-scoped constant.** `static` here means "visible only in this `.cpp` file" (internal linkage). This is the whitelist of OSM highway values that represent actual roads we want to route on. A `std::unordered_set<std::string>` allows O(1) average-case membership checks (`find`).

```cpp
bool OSMParser::isHighway(const pugi::xml_node& way) {
    for (pugi::xml_node tag = way.child("tag"); tag; tag = tag.next_sibling("tag")) {
        if (std::string(tag.attribute("k").value()) == "highway") {
            std::string v = tag.attribute("v").value();
            if (VALID_HIGHWAY_TYPES.find(v) != VALID_HIGHWAY_TYPES.end()) {
                return true;
            }
        }
    }
    return false;
}
```
**User-defined method.** Iterates over all `<tag>` children of the way element:
- `way.child("tag")` — **built-in pugixml method** that gets the first `<tag>` child element
- `tag.next_sibling("tag")` — **built-in pugixml method** that advances to the next `<tag>` sibling; returns null/empty when no more exist (which terminates the loop)
- `tag.attribute("k").value()` — **built-in pugixml chain**: `.attribute("k")` gets the XML attribute with key `k`; `.value()` gets its string value (e.g., `"highway"`)
- `VALID_HIGHWAY_TYPES.find(v) != VALID_HIGHWAY_TYPES.end()` — checks if `v` is in our whitelist

```cpp
bool OSMParser::isOneway(const pugi::xml_node& way) {
    for (pugi::xml_node tag = way.child("tag"); tag; tag = tag.next_sibling("tag")) {
        if (std::string(tag.attribute("k").value()) == "oneway") {
            std::string v = tag.attribute("v").value();
            if (v == "yes" || v == "1" || v == "true") {
                return true;
            }
        }
    }
    return false;
}
```
**User-defined method.** Checks if `oneway=yes` (or `1` or `true`) is present. OSM allows multiple representations of "yes" for the oneway tag, so all three variants are checked.

```cpp
void OSMParser::parse(
    const std::string& filepath,
    Graph<int, double>& graph,
    std::vector<GeoNode>& nodes,
    IDMapper& mapper
) {
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file(filepath.c_str());
```
**`pugi::xml_document doc`** — **built-in pugixml type** representing the parsed XML DOM in memory.
**`doc.load_file(filepath.c_str())`** — **built-in pugixml method** that reads and parses the file. `.c_str()` converts `std::string` to a C-style `const char*` that `pugixml` requires.

```cpp
    if (!result) {
        throw std::runtime_error("Failed to parse OSM file: " + std::string(result.description()));
    }
```
`result` evaluates to `false` if loading failed (file not found, malformed XML). `result.description()` — **built-in pugixml method** returning a human-readable error string.

```cpp
    pugi::xml_node osm_root = doc.child("osm");
    if (!osm_root) {
        throw std::runtime_error("Invalid OSM file: missing <osm> root element");
    }
```
`doc.child("osm")` — **built-in pugixml method** that returns the first child element named `"osm"`. Returns an empty/null node if not found, which evaluates to `false`.

```cpp
    // PASS 1: Collect all nodes
    std::unordered_map<long long, GeoNode> node_map;
    for (pugi::xml_node node = osm_root.child("node"); node; node = node.next_sibling("node")) {
        long long id = node.attribute("id").as_llong();
        double lat = node.attribute("lat").as_double();
        double lon = node.attribute("lon").as_double();
        node_map[id] = GeoNode{id, lat, lon};
    }
```
**First pass.** Iterates all `<node>` elements under the `<osm>` root using the same sibling traversal pattern as `isHighway`. For each node:
- `as_llong()` — **built-in pugixml method** parsing the attribute string to a `long long`
- `as_double()` — **built-in pugixml method** parsing to a `double`
- `node_map[id] = GeoNode{...}` — stores by OSM ID for fast lookup in Pass 2

```cpp
    // PASS 2: Build graph edges from ways
    for (pugi::xml_node way = osm_root.child("way"); way; way = way.next_sibling("way")) {
        if (!isHighway(way)) continue;
        bool oneway = isOneway(way);
        std::vector<long long> ref_sequence;
        for (pugi::xml_node nd = way.child("nd"); nd; nd = nd.next_sibling("nd")) {
            ref_sequence.push_back(nd.attribute("ref").as_llong());
        }
```
**Second pass.** For each highway way, collects the node ID sequence (`ref_sequence`). `way.child("nd")` / `nd.next_sibling("nd")` — iterates `<nd>` elements inside the way.

```cpp
        for (size_t i = 0; i < ref_sequence.size() - 1; i++) {
            long long osm_u = ref_sequence[i];
            long long osm_v = ref_sequence[i + 1];
            int dense_u = mapper.getOrCreate(osm_u);
            int dense_v = mapper.getOrCreate(osm_v);
            // ... resize nodes and assign GeoNodes...
            double weight = haversine::distance(node_map[osm_u], node_map[osm_v]);
            graph.addEdge(dense_u, dense_v, weight, !oneway);
        }
```
For each consecutive pair of node references:
- `mapper.getOrCreate(osm_u)` — **user-defined method** that converts the 64-bit OSM ID to a dense integer (creating the mapping if new)
- `haversine::distance(...)` — **user-defined function** computing edge weight in km
- `graph.addEdge(..., !oneway)` — `!oneway` means "bidirectional" — if the road is NOT oneway, add edges in both directions

---

## Part 2 — Worked Example: Parsing way 2002 (oneway)

```text
way 2002: nd refs = [1003, 1004, 1005], oneway=yes

ref_sequence = [1003, 1004, 1005]

i=0: osm_u=1003, osm_v=1004
  dense_u = mapper.getOrCreate(1003) = 2
  dense_v = mapper.getOrCreate(1004) = 3
  weight = haversine(node_map[1003], node_map[1004]) ≈ 0.087 km
  graph.addEdge(2, 3, 0.087, false)  ← directed only!

i=1: osm_u=1004, osm_v=1005
  dense_u = 3, dense_v = 4
  weight ≈ 0.087 km
  graph.addEdge(3, 4, 0.087, false)  ← directed only!
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| Two-pass strategy | Pass 1 collects nodes; Pass 2 builds edges — handles arbitrary XML ordering |
| `pugixml` traversal | `child("tag")` + `next_sibling("tag")` is the idiomatic DOM iteration pattern |
| `VALID_HIGHWAY_TYPES` | O(1) whitelist lookup avoids routing on rivers, buildings, etc. |
| `!oneway` parameter | Directly maps OSM tag to graph bidirectionality flag |
| `O(N + E)` complexity | Each node and each way-segment is visited exactly once |
