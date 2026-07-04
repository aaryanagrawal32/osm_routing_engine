# 01 — OpenStreetMap (OSM) Explained

> **Context for this project:** Your routing engine reads `.osm` files, parses their geographic data, and uses it to find shortest paths between real-world locations. This document explains *what* that data actually is and *why* it is structured the way it is.

---

## Table of Contents

1. [What is OpenStreetMap?](#1-what-is-openstreetmap)
2. [The Three Core Primitives](#2-the-three-core-primitives)
   - 2.1 [Nodes](#21-nodes)
   - 2.2 [Ways](#22-ways)
   - 2.3 [Relations](#23-relations)
3. [Tags — The Key-Value Metadata System](#3-tags--the-key-value-metadata-system)
4. [Your `sample.osm` File — Every Line Explained](#4-your-sampleosm-file--every-line-explained)
5. [Why OSM IDs Are Huge 64-bit Numbers](#5-why-osm-ids-are-huge-64-bit-numbers)
6. [OSM Highway Tags — What Your Parser Accepts](#6-osm-highway-tags--what-your-parser-accepts)
7. [The Oneway Tag and Directed Graphs](#7-the-oneway-tag-and-directed-graphs)
8. [How the Data Flows Into Your Engine](#8-how-the-data-flows-into-your-engine)
9. [Where to Get Real OSM Data](#9-where-to-get-real-osm-data)
10. [Quick Reference Cheat Sheet](#10-quick-reference-cheat-sheet)

---

## 1. What is OpenStreetMap?

OpenStreetMap (OSM) is a **free, editable map of the entire world**, built collaboratively by millions of volunteers — much like Wikipedia, but for geographic data.

- **Founded:** 2004 by Steve Coast in the UK.
- **Data license:** Open Database License (ODbL) — you can use it freely.
- **Scale:** Over 10 billion GPS nodes, billions of way segments, covering every country on Earth.

**Think of it like this:**

| Wikipedia | OpenStreetMap |
|-----------|---------------|
| Anyone can edit articles | Anyone can edit map data |
| Articles have categories and tags | Map elements have key-value tags |
| Text stored as wiki markup | Geodata stored as XML / protobuf |
| Serves knowledge | Serves geography |

Unlike Google Maps (proprietary, closed), OSM data can be:
- Downloaded freely for any region
- Used in routing engines, apps, research
- Processed with custom tools — exactly what your project does

---

## 2. The Three Core Primitives

OSM has **exactly three types of geographic objects**. Everything on the map — a street corner, a motorway, a country border, a lake — is represented using one or more of these:

---

### 2.1 Nodes

A **node** is the simplest element: a **single geographic point** defined by:
- A unique **ID** (64-bit integer)
- A **latitude** (decimal degrees, North/South)
- A **longitude** (decimal degrees, East/West)

```xml
<node id="1001" lat="22.3149" lon="87.3105"/>
```

**What nodes represent:**
- Points of interest: a traffic light, a bus stop, a shop entrance
- Vertices in a road network (your use case)
- Curve points along a road (shape nodes with no special meaning)

**In your project:** The `GeoNode` struct stores exactly this information:

```cpp
// include/osm/Haversine.hpp
struct GeoNode {
    long long osm_id;   // The id="1001" from XML
    double    lat;      // The lat="22.3149" from XML
    double    lon;      // The lon="87.3105" from XML
};
```

Every node in your project is parsed and stored in a temporary `unordered_map<long long, GeoNode> node_map` during the first pass of `OSMParser::parse()`.

---

### 2.2 Ways

A **way** is an **ordered list of node references** that forms a line or shape.

```xml
<way id="2001">
    <nd ref="1001"/>
    <nd ref="1002"/>
    <nd ref="1003"/>
    <tag k="highway" v="residential"/>
    <tag k="name" v="Main Avenue"/>
</way>
```

A way does **not** store coordinates directly — it only stores **references** (`ref`) to node IDs. The coordinates come from the `<node>` elements.

**What ways represent:**
- Roads, streets, highways (your use case — anything with `highway` tag)
- Rivers, canals (tagged `waterway`)
- Building outlines (tagged `building`)
- Railways, cycle paths, footpaths

**Critically for routing:** A way represents a **named road segment** connecting multiple intersections. Each consecutive pair of node references in a way becomes a **graph edge** in your routing engine.

```
Way 2001: [1001] → [1002] → [1003]
Becomes graph edges: 1001↔1002  and  1002↔1003
```

**In your project** (`OSMParser.cpp`):
```cpp
// For each consecutive pair of node refs in the way:
for (size_t i = 0; i < ref_sequence.size() - 1; i++) {
    long long osm_u = ref_sequence[i];
    long long osm_v = ref_sequence[i + 1];
    // ... compute distance and add edge to graph
    graph.addEdge(dense_u, dense_v, weight, !oneway);
}
```

---

### 2.3 Relations

A **relation** groups multiple nodes, ways, or other relations to describe complex structures:

```xml
<relation id="305691">
    <member type="way" ref="12345" role="outer"/>
    <member type="way" ref="12346" role="inner"/>
    <tag k="type" v="multipolygon"/>
    <tag k="name" v="Lake Victoria"/>
</relation>
```

**What relations represent:**
- Turn restrictions ("no left turn from Road A onto Road B")
- Bus routes (a sequence of many roads)
- Administrative boundaries (country, state, city borders)
- Complex lakes or forests (multiple polygons)

> **Your project does NOT use relations.** The `OSMParser` only reads `<node>` and `<way>` elements. This is perfectly fine for basic routing — turn restrictions and route relations are advanced features that would require significant additional parsing logic.

---

## 3. Tags — The Key-Value Metadata System

Tags are **key-value pairs** that describe what an OSM element *is* and its properties. Every node, way, and relation can have any number of tags.

```xml
<tag k="highway"  v="residential"/>
<tag k="name"     v="Main Avenue"/>
<tag k="oneway"   v="yes"/>
<tag k="maxspeed" v="50"/>
<tag k="surface"  v="asphalt"/>
```

**Structure:**
- `k` = the key (the property name)
- `v` = the value (the property value)

Tags are completely **flexible** — there is no strict schema. The community agrees on conventions, but anyone can add any tag. The OSM wiki documents thousands of standard tags.

**Tags your project uses:**

| Tag Key    | Tag Value            | Meaning in your project                         |
|------------|----------------------|-------------------------------------------------|
| `highway`  | `residential`, etc.  | "This way is a road" — include it in the graph |
| `oneway`   | `yes` / `1` / `true` | Add edge in one direction only                  |
| `name`     | any string           | Not used by your engine (but present in OSM)    |

---

## 4. Your `sample.osm` File — Every Line Explained

```xml
<?xml version="1.0" encoding="UTF-8"?>
```
**XML declaration.** Tells the parser: this is an XML file, encoded in UTF-8. `pugixml` reads this first to understand how to decode the file's bytes.

---

```xml
<osm version="0.6">
```
**Root element.** Every `.osm` file starts with `<osm>`. The `version="0.6"` is the OSM API version — stable since 2009. Your parser finds this with `doc.child("osm")`.

---

```xml
  <node id="1001" lat="22.3149" lon="87.3105"/>
  <node id="1002" lat="22.3155" lon="87.3112"/>
  ...
  <node id="1008" lat="22.3185" lon="87.3145"/>
```
**8 geographic points.** These coordinates (`22.31°N, 87.31°E`) are located near **IIT Kharagpur campus**, West Bengal, India.

Each `<node>` is a self-closing XML tag (ends with `/>`) because it has no child elements.

**Your parser reads these in Pass 1:**
```cpp
for (pugi::xml_node node = osm_root.child("node");
     node; node = node.next_sibling("node")) {
    long long id  = node.attribute("id").as_llong();
    double    lat = node.attribute("lat").as_double();
    double    lon = node.attribute("lon").as_double();
    node_map[id] = GeoNode{id, lat, lon};  // Store temporarily
}
```

---

```xml
  <!-- Disconnected node -->
  <node id="9999" lat="22.3200" lon="87.3200"/>
```
**An isolated node.** It is stored in `node_map` during Pass 1, but since no `<way>` ever uses `ref="9999"`, it never gets a dense ID from `IDMapper` and never enters the routing graph. This tests graceful handling of orphan nodes.

---

```xml
  <way id="2001">
    <nd ref="1001"/>
    <nd ref="1002"/>
    <nd ref="1003"/>
    <tag k="highway" v="residential"/>
    <tag k="name" v="Main Avenue"/>
  </way>
```
**A two-way residential road.** No `oneway` tag → `isOneway()` returns `false`.
```
graph.addEdge(dense(1001), dense(1002), haversine(1001,1002), true)
graph.addEdge(dense(1002), dense(1003), haversine(1002,1003), true)
```
Both edges are bidirectional — you can travel in either direction on Main Avenue.

---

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
**A one-way secondary road.** `isOneway()` returns `true`.
```
graph.addEdge(dense(1003), dense(1004), dist, false)  // one direction only
graph.addEdge(dense(1004), dense(1005), dist, false)  // one direction only
```
Traffic can only flow 1003→1004→1005. You cannot route backwards on this way.

---

```xml
  <way id="2003">
    <nd ref="1005"/>
    <nd ref="1006"/>
    <nd ref="1007"/>
    <nd ref="1008"/>
    <tag k="highway" v="tertiary"/>
  </way>
```
**A two-way tertiary road** with 4 nodes → 3 consecutive edges. No name tag is fine — OSM names are optional. Creates bidirectional edges: 1005↔1006, 1006↔1007, 1007↔1008.

---

```xml
</osm>
```
**Closing root tag.** `pugixml` requires every opening tag to have a matching close. A missing close tag would cause `doc.load_file()` to fail, triggering your `std::runtime_error`.

---

## 5. Why OSM IDs Are Huge 64-bit Numbers

When OpenStreetMap launched in 2004, it used 32-bit integers (max ~2.1 billion). As the database grew to hundreds of millions of elements, 32-bit ran out. In **2013**, OSM migrated permanently to 64-bit IDs.

**Practical consequence:** Real OSM IDs like `4294967296` or `9,812,734,521` are completely normal — that is not a bug.

**Why this causes a problem for array-based storage:**

```cpp
// WRONG! If we tried using OSM ID as array index:
GeoNode nodes[9812734521];  // ~78 GB of RAM just for the array. Instant crash.
```

**The solution — IDMapper:**

```
OSM ID (raw)    →   Dense ID (sequential)
────────────────────────────────────────
4294967296      →   0
7823641092      →   1
9812734521      →   2
8000000000      →   3
```

A city with 500,000 road nodes now uses indices 0–499,999. A `vector<GeoNode>` of 500,000 elements costs ~12 MB instead of ~78 GB.

See `04_graph_and_IDMapper.md` for the full `IDMapper` implementation walkthrough.

---

## 6. OSM Highway Tags — What Your Parser Accepts

Not every `<way>` in an OSM file is a road. OSM ways include rivers, canals, building outlines, fences, coastlines, and much more. Your parser must **filter** ways to only include actual drivable roads.

The filtering is done with this allowlist in `OSMParser.cpp`:

```cpp
static const std::unordered_set<std::string> VALID_HIGHWAY_TYPES = {
    "motorway",       // Highest-speed grade-separated expressways
    "trunk",          // Major roads, near-motorway level
    "primary",        // Main inter-city roads
    "secondary",      // Regional connector roads
    "tertiary",       // Local connector roads
    "unclassified",   // Minor roads
    "residential",    // Streets within housing areas
    "service",        // Driveways, parking aisles, private access roads
    "motorway_link",  // On-ramps and off-ramps for motorways
    "trunk_link",     
    "primary_link",   
    "secondary_link", 
    "tertiary_link",  
    "living_street",  // Pedestrian-priority streets where cars are guests
    "road"            // Unknown/unclassified catch-all
};
```

**Ways that get SKIPPED (not in the allowlist):**

| Tag Value | Example |
|-----------|---------|
| `footway` | Pedestrian paths in parks |
| `cycleway` | Dedicated bicycle paths |
| `path` | Hiking trails |
| `waterway` | Rivers, canals |
| `railway` | Train tracks |
| `building` | Building footprint outlines |
| *(no highway tag)* | Lakes, forests, etc. |

The check happens in `isHighway()`:
```cpp
bool OSMParser::isHighway(const pugi::xml_node& way) {
    for (pugi::xml_node tag = way.child("tag");
         tag; tag = tag.next_sibling("tag")) {
        if (std::string(tag.attribute("k").value()) == "highway") {
            std::string v = tag.attribute("v").value();
            return VALID_HIGHWAY_TYPES.find(v) != VALID_HIGHWAY_TYPES.end();
        }
    }
    return false;   // No highway tag at all → skip
}
```

---

## 7. The Oneway Tag and Directed Graphs

Real roads have traffic direction rules. OSM models this with the `oneway` tag:

| Tag | Value | Effect on Graph |
|-----|-------|-----------------|
| `oneway` | `yes` / `1` / `true` | Directed edge (only u → v) |
| `oneway` | `-1` | Reversed direction (v → u) — **not handled in current code** |
| *(absent)* | — | Bidirectional edges (u ↔ v) |

Your `isOneway()` check:
```cpp
bool OSMParser::isOneway(const pugi::xml_node& way) {
    for (pugi::xml_node tag = way.child("tag");
         tag; tag = tag.next_sibling("tag")) {
        if (std::string(tag.attribute("k").value()) == "oneway") {
            std::string v = tag.attribute("v").value();
            if (v == "yes" || v == "1" || v == "true") return true;
        }
    }
    return false;
}
```

Then in `parse()`:
```cpp
bool oneway = isOneway(way);
// ...
graph.addEdge(dense_u, dense_v, weight, !oneway);
//                                       ^^^^^^^^
// !oneway == true  → bidirectional (two edges stored)
// !oneway == false → one direction only (one edge stored)
```

> **Potential enhancement:** Handle `oneway=-1` by reversing the `ref_sequence` vector before processing. This would correctly model reverse-oneway roads (rare but they exist).

---

## 8. How the Data Flows Into Your Engine

```
sample.osm (XML file on disk)
       │
       │  pugixml::xml_document::load_file()
       │  Parses entire XML into memory as a DOM tree
       ▼
In-Memory XML DOM Tree
       │
       │  PASS 1: iterate <node> elements
       ▼
node_map: unordered_map<long long, GeoNode>
   {1001 → GeoNode{1001, 22.3149, 87.3105}}
   {1002 → GeoNode{1002, 22.3155, 87.3112}}
   ...  (temporary — only used during parsing)
       │
       │  PASS 2: iterate <way> elements
       │  Skip non-highway ways
       ▼
For each highway way, for each consecutive nd pair:
   ┌────────────────────────────────────────────────────┐
   │  osm_u = ref_sequence[i]                           │
   │  osm_v = ref_sequence[i+1]                         │
   │  dense_u = mapper.getOrCreate(osm_u)  // 0,1,2,.. │
   │  dense_v = mapper.getOrCreate(osm_v)               │
   │  nodes[dense_u] = node_map[osm_u]    // store geo  │
   │  weight = haversine::distance(u, v)  // km         │
   │  graph.addEdge(dense_u, dense_v, weight, !oneway)  │
   └────────────────────────────────────────────────────┘
       │
       ▼
OUTPUT:
  Graph<int,double>    ← adjacency list (dense IDs as nodes)
  vector<GeoNode>      ← lat/lon lookup by dense ID
  IDMapper             ← osm_id ↔ dense_id translation
       │
       │  A* algorithm runs on the Graph
       ▼
vector<int> path       ← sequence of dense node IDs
       │
       │  GeoJSONExporter converts dense IDs → lat/lon
       ▼
route.geojson          ← file for the Leaflet.js visualizer
```

---

## 9. Where to Get Real OSM Data

To test with real city data beyond `sample.osm`:

### Option A: Geofabrik (Recommended)
Pre-extracted regional dumps, updated daily:
- **Global index:** https://download.geofabrik.de/
- **India:** https://download.geofabrik.de/asia/india.html
- Download a state `.osm.pbf` → convert to `.osm` with `osmium` tool

### Option B: Overpass API (Small Bounding Boxes)
Direct HTTP request for a specific area:
```
https://overpass-api.de/api/map?bbox=87.28,22.28,87.37,22.38
```
This returns raw `.osm` XML for the IIT KGP campus area (~few MB, perfect for testing).

### Option C: JOSM Editor
- Download JOSM (Java OSM editor)
- File → Download from OSM → draw bounding box → export as `.osm`

---

## 10. Quick Reference Cheat Sheet

```
OSM ELEMENT    XML EXAMPLE                              YOUR PROJECT
─────────────────────────────────────────────────────────────────────
node           <node id="X" lat="Y" lon="Z"/>           GeoNode struct
way            <way id="X"><nd ref="N"/></way>          Graph edges
relation       <relation>...</relation>                 NOT USED
tag            <tag k="highway" v="residential"/>       Routing filter
─────────────────────────────────────────────────────────────────────
osm_id         64-bit int (e.g. 9812734521)             IDMapper input
dense_id       sequential int (0, 1, 2, ...)            Array index
─────────────────────────────────────────────────────────────────────
highway tag    any of 15 accepted values                Include in graph
oneway tag     yes / 1 / true                           Directed edge only
─────────────────────────────────────────────────────────────────────
```

---

*Next: [02 — XML Format & pugixml Library](./02_XML_and_pugixml.md)*
