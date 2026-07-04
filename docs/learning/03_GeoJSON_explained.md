# 03 — GeoJSON Format Explained

> **Context for this project:** After A* finds the shortest path (a sequence of node IDs), your `GeoJSONExporter` converts that path into a GeoJSON file (`route.geojson`). That file is then loaded by the `map.html` Leaflet.js visualizer to draw the route on an interactive map. This document explains GeoJSON from the ground up, then maps every detail to your project's code.

---

## Table of Contents

1. [What is GeoJSON?](#1-what-is-geojson)
2. [JSON Refresher — The Foundation of GeoJSON](#2-json-refresher--the-foundation-of-geojson)
   - 2.1 [JSON Data Types](#21-json-data-types)
   - 2.2 [JSON Objects and Arrays](#22-json-objects-and-arrays)
   - 2.3 [Nesting and Structure](#23-nesting-and-structure)
3. [GeoJSON Specification — The Full Picture](#3-geojson-specification--the-full-picture)
   - 3.1 [Geometry Types](#31-geometry-types)
   - 3.2 [Feature](#32-feature)
   - 3.3 [FeatureCollection](#33-featurecollection)
4. [THE MOST IMPORTANT RULE: Coordinate Order](#4-the-most-important-rule-coordinate-order)
5. [Your `route.geojson` — Structure Explained](#5-your-routegeojson--structure-explained)
6. [Your `GeoJSONExporter.cpp` — Complete Line-by-Line Walkthrough](#6-your-geojsonexportercpp--complete-line-by-line-walkthrough)
   - 6.1 [`totalDistance()`](#61-totaldistance)
   - 6.2 [`toGeoJSON()`](#62-togeojson)
   - 6.3 [`toFile()`](#63-tofile)
7. [How Leaflet.js Reads the GeoJSON](#7-how-leafletjs-reads-the-geojson)
8. [The Complete Output Pipeline](#8-the-complete-output-pipeline)
9. [GeoJSON vs Other Geographic Formats](#9-geojson-vs-other-geographic-formats)
10. [Validating Your GeoJSON Output](#10-validating-your-geojson-output)
11. [Quick Reference Cheat Sheet](#11-quick-reference-cheat-sheet)

---

## 1. What is GeoJSON?

**GeoJSON** is a standard format for encoding **geographic data structures** using JSON (JavaScript Object Notation).

- **Defined by:** RFC 7946 (Internet Engineering Task Force, 2016)
- **Built on:** Plain JSON — any JSON parser can read it
- **Use cases:** Web maps, routing APIs, GIS tools, mobile map apps
- **Used by:** Google Maps API, Mapbox, Leaflet.js, QGIS, PostGIS

**Why does your project use GeoJSON?**

Your C++ routing engine computes a path as a list of dense node IDs:
```
[0, 1, 2, 3, 4, 5]    ← internal representation (meaningless outside the engine)
```

To display this on a web map (Leaflet.js), you need to convert those IDs to **real-world coordinates** in a format the browser understands. GeoJSON is the universal language for this — Leaflet.js can directly render it as a line on a map.

**The data flow:**
```
A* result: [0, 1, 2, 3]  →  GeoJSONExporter  →  route.geojson  →  Leaflet.js  →  Map!
```

---

## 2. JSON Refresher — The Foundation of GeoJSON

GeoJSON is JSON with geographic conventions on top. If you already know JSON, skip to Section 3.

### 2.1 JSON Data Types

JSON has exactly **6 data types**:

| Type | Example | Notes |
|------|---------|-------|
| **String** | `"hello"` | Always double-quoted |
| **Number** | `42`, `3.14`, `-7` | No quotes, supports decimals |
| **Boolean** | `true`, `false` | Lowercase only |
| **Null** | `null` | Represents "no value" |
| **Object** | `{"key": "value"}` | Key-value pairs |
| **Array** | `[1, 2, 3]` | Ordered list |

---

### 2.2 JSON Objects and Arrays

**JSON Object** — a collection of **named values** (like a dictionary):
```json
{
    "name": "Alice",
    "age": 25,
    "active": true
}
```
- Enclosed in `{ }`
- Keys are **always strings** (in double quotes)
- Values can be **any JSON type**
- Key-value pairs separated by `,`
- Key and value separated by `:`

**JSON Array** — an **ordered list** of values:
```json
[10, 20, 30, "hello", true, null]
```
- Enclosed in `[ ]`
- Values separated by `,`
- Values can be **any JSON type** (even mixed)
- **Order matters** — position [0] is the first element

---

### 2.3 Nesting and Structure

JSON can be nested arbitrarily deep — objects inside arrays inside objects:

```json
{
    "city": "Kharagpur",
    "coordinates": [22.3149, 87.3105],
    "roads": [
        {"name": "Main Avenue", "type": "residential"},
        {"name": "GT Road",     "type": "primary"}
    ]
}
```

This nesting is what makes JSON good for structured geographic data.

---

## 3. GeoJSON Specification — The Full Picture

GeoJSON defines a set of **standardized object types** for encoding geography.

### 3.1 Geometry Types

GeoJSON has **7 geometry types**:

| Type | Description | Example |
|------|-------------|---------|
| `Point` | A single location | A bus stop, a city center |
| `MultiPoint` | Several points | Multiple bus stops |
| `LineString` | A line through multiple points | **A road, a route ← your use case** |
| `MultiLineString` | Several lines | Multiple disconnected routes |
| `Polygon` | A closed area | A building, a park, a country |
| `MultiPolygon` | Several areas | Multiple islands of one country |
| `GeometryCollection` | Mixed geometry types | Anything complex |

**Your project uses `LineString`** because a route is a line connecting an ordered sequence of geographic points.

A `LineString` geometry object looks like:
```json
{
    "type": "LineString",
    "coordinates": [
        [87.3105, 22.3149],
        [87.3112, 22.3155],
        [87.3118, 22.3160]
    ]
}
```
Note: each coordinate is an array `[longitude, latitude]`.

---

### 3.2 Feature

A **Feature** wraps a geometry with optional **properties** (arbitrary metadata):

```json
{
    "type": "Feature",
    "properties": {
        "total_distance_km": 1.247,
        "node_count": 6,
        "route_name": "Campus Route"
    },
    "geometry": {
        "type": "LineString",
        "coordinates": [
            [87.3105, 22.3149],
            [87.3112, 22.3155]
        ]
    }
}
```

Think of a Feature as: **"here is a geometric shape, and here is some data about it"**.

- `type` must be `"Feature"` (exact string, capital F)
- `properties` can be any JSON object, or `null`
- `geometry` is a GeoJSON geometry object

---

### 3.3 FeatureCollection

A **FeatureCollection** groups multiple Features:

```json
{
    "type": "FeatureCollection",
    "features": [
        {
            "type": "Feature",
            "properties": {"name": "Route A"},
            "geometry": { "type": "LineString", "coordinates": [...] }
        },
        {
            "type": "Feature",
            "properties": {"name": "Waypoint"},
            "geometry": { "type": "Point", "coordinates": [87.3149, 22.3155] }
        }
    ]
}
```

**Your project outputs a `FeatureCollection` with a single `Feature`** (the route). Using `FeatureCollection` even for one feature is the correct approach — it makes the output compatible with any GeoJSON consumer (Leaflet, Mapbox, QGIS, etc.) which all expect a `FeatureCollection`.

---

## 4. THE MOST IMPORTANT RULE: Coordinate Order

> ⚠️ **This is the single most common bug in GeoJSON development.**

GeoJSON coordinates are always in **`[longitude, latitude]` order** — NOT `[latitude, longitude]`.

This is the **opposite** of how most humans think about coordinates, and the opposite of how OSM stores them (`lat` first, then `lon`).

**Why?**
- Mathematical convention: coordinates are typically (x, y) = (East-West, North-South)
- Longitude = x-axis (East-West movement)
- Latitude = y-axis (North-South movement)
- GeoJSON follows math convention: `[x, y]` = `[longitude, latitude]`

**OSM vs GeoJSON:**
```
OSM:     lat="22.3149"  lon="87.3105"    → stored as lat first
GeoJSON: [87.3105, 22.3149]              → longitude first!
```

**In your `GeoJSONExporter.cpp`:**
```cpp
// CRITICAL: GeoJSON requires [longitude, latitude]
ss << "          [" << node.lon << ", " << node.lat << "]";
//                         ^^^             ^^^
//                      longitude       latitude
```

**What happens if you get it wrong?**
Your route would appear in the **wrong location** on the map — typically in the ocean or at the wrong continent — because latitude and longitude are swapped. The route shape would be a mirror image.

---

## 5. Your `route.geojson` — Structure Explained

Here is an example of what your `GeoJSONExporter` actually outputs for the `sample.osm` path `[0, 1, 2]` (dense IDs → coordinates from nodes 1001, 1002, 1003):

```json
{
  "type": "FeatureCollection",
  "features": [
    {
      "type": "Feature",
      "properties": {
        "total_distance_km": 0.174213,
        "node_count": 3
      },
      "geometry": {
        "type": "LineString",
        "coordinates": [
          [87.310500, 22.314900],
          [87.311200, 22.315500],
          [87.311800, 22.316000]
        ]
      }
    }
  ]
}
```

**Every field explained:**

| JSON Field | Value | Meaning |
|------------|-------|---------|
| `"type": "FeatureCollection"` | fixed string | RFC 7946 root object type |
| `"features"` | array | contains all the geographic features |
| `"type": "Feature"` | fixed string | RFC 7946 feature wrapper |
| `"properties"` | object | metadata about this route |
| `"total_distance_km"` | float | sum of Haversine distances along path |
| `"node_count"` | int | number of nodes in the path |
| `"geometry"` | object | the actual shape |
| `"type": "LineString"` | fixed string | a sequence of connected points |
| `"coordinates"` | array of arrays | each inner array is `[lon, lat]` |

---

## 6. Your `GeoJSONExporter.cpp` — Complete Line-by-Line Walkthrough

### 6.1 `totalDistance()`

```cpp
double GeoJSONExporter::totalDistance(
    const std::vector<int>& path,
    const std::vector<GeoNode>& nodes)
{
    if (path.size() < 2) return 0.0;
```
Guard: a path with 0 or 1 nodes has zero length.

```cpp
    double dist = 0.0;
    for (size_t i = 0; i < path.size() - 1; i++) {
        dist += haversine::distance(nodes[path[i]], nodes[path[i+1]]);
    }
    return dist;
}
```

**What this computes:**
```
path = [0, 1, 2, 3]

dist = haversine(nodes[0], nodes[1])    // segment 0→1
     + haversine(nodes[1], nodes[2])    // segment 1→2
     + haversine(nodes[2], nodes[3])    // segment 2→3
```

`path[i]` is a dense node ID → used as index into `nodes[]` to get the `GeoNode` with lat/lon. `haversine::distance(GeoNode, GeoNode)` uses the overload that takes two `GeoNode` structs directly.

---

### 6.2 `toGeoJSON()`

```cpp
std::string GeoJSONExporter::toGeoJSON(
    const std::vector<int>& path,
    const std::vector<GeoNode>& nodes)
{
    if (path.empty()) {
        throw std::invalid_argument("Cannot export empty path to GeoJSON");
    }
```
Guard: an empty path (no route found) cannot be exported. `std::invalid_argument` is the appropriate exception type for bad input parameters.

```cpp
    double dist_km = totalDistance(path, nodes);

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(6);
```
**`std::ostringstream`:** An in-memory string buffer that you can write to with `<<` just like `std::cout`. At the end, `ss.str()` gives you the entire built string. This is the standard C++ idiom for building strings piece-by-piece without repeated allocations.

**`std::fixed << std::setprecision(6)`:** Sets output format for all subsequent floats:
- `std::fixed` → use fixed-point notation (not scientific notation like `2.23e+01`)
- `std::setprecision(6)` → always show 6 decimal places
- This is important for coordinates: `22.314900` not `22.3149` not `2.2315e+01`

6 decimal places gives ~0.1 meter precision for GPS coordinates — more than enough for road routing.

```cpp
    ss << "{\n";
    ss << "  \"type\": \"FeatureCollection\",\n";
    ss << "  \"features\": [\n";
    ss << "    {\n";
    ss << "      \"type\": \"Feature\",\n";
    ss << "      \"properties\": {\n";
    ss << "        \"total_distance_km\": " << dist_km << ",\n";
    ss << "        \"node_count\": "        << path.size() << "\n";
    ss << "      },\n";
    ss << "      \"geometry\": {\n";
    ss << "        \"type\": \"LineString\",\n";
    ss << "        \"coordinates\": [\n";
```

**Why manual string building instead of a JSON library?**
For a simple, fixed structure like yours (always one LineString), manual building is perfectly fine and avoids adding another dependency. A JSON library would add value if you needed to build complex or variable structures.

Note the `\"` escape sequences — in C++ string literals, `\"` represents a literal double-quote character `"`. This is necessary because the string itself is delimited by `"`.

```cpp
    for (size_t i = 0; i < path.size(); i++) {
        const auto& node = nodes[path[i]];
        // CRITICAL: GeoJSON requires [longitude, latitude]
        ss << "          [" << node.lon << ", " << node.lat << "]";
        if (i < path.size() - 1) {
            ss << ",\n";    // comma after all but last coordinate
        } else {
            ss << "\n";     // no trailing comma on last element
        }
    }
```

**The coordinate loop:**
- `path[i]` → dense node ID (e.g. `2`)
- `nodes[path[i]]` → `GeoNode` with `osm_id`, `lat`, `lon`
- `const auto& node` → reference to avoid copying the struct
- Outputs `[longitude, latitude]` — the GeoJSON-required order

**Trailing comma rule:** JSON does not allow a trailing comma after the last array element. The `if/else` ensures the last coordinate has no comma:
```
[87.310500, 22.314900],     ← has comma
[87.311200, 22.315500],     ← has comma
[87.311800, 22.316000]      ← NO comma (last element)
```

```cpp
    ss << "        ]\n";    // close "coordinates"
    ss << "      }\n";      // close "geometry"
    ss << "    }\n";        // close the Feature object
    ss << "  ]\n";          // close "features" array
    ss << "}\n";            // close root FeatureCollection object

    return ss.str();        // Extract the built string
}
```

The JSON structure is closed from inside out: coordinates → geometry → feature → features array → root object.

---

### 6.3 `toFile()`

```cpp
void GeoJSONExporter::toFile(
    const std::vector<int>& path,
    const std::vector<GeoNode>& nodes,
    const std::string& filename)
{
    std::string json = toGeoJSON(path, nodes);   // Build the string first

    std::ofstream out(filename);                 // Open file for writing
    if (!out) {
        throw std::runtime_error(
            "Could not open file for writing: " + filename);
    }
    out << json;    // Write entire JSON string to file
}
```

**`std::ofstream`:** Output file stream. Opens a file for writing. If the file doesn't exist, it creates it. If it does exist, it **truncates** (overwrites) it. Closing happens automatically when `out` goes out of scope (RAII).

**`if (!out)`:** An `ofstream` converts to `false` if it failed to open (e.g. directory doesn't exist, no write permission). Always check this — silent write failures are hard to debug.

The file is written to the `output/` directory in your project (e.g. `output/route.geojson`), which is where `map.html` expects to find it.

---

## 7. How Leaflet.js Reads the GeoJSON

Your `map.html` uses **Leaflet.js** — a popular JavaScript mapping library. Here is how it consumes the GeoJSON your C++ engine produces:

```html
<!-- map.html: loading Leaflet from CDN -->
<link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
<script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
```

In `map.js` (the companion JavaScript file), the user uploads a `.geojson` file via the file input, and Leaflet renders it:

```javascript
// Pseudocode of what map.js does:
const map = L.map('map').setView([22.3149, 87.3105], 15);

// Add OpenStreetMap tile layer (the background map)
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png').addTo(map);

// When user uploads route.geojson:
reader.onload = function(e) {
    const geojson = JSON.parse(e.target.result);   // Parse the JSON string

    L.geoJSON(geojson, {                            // Render it on the map
        style: { color: '#ff0000', weight: 4 }      // Red line, 4px wide
    }).addTo(map);
};
```

**`L.geoJSON(data)`** is Leaflet's built-in GeoJSON renderer. It:
1. Reads `data.type` to identify it as a `FeatureCollection`
2. Iterates `data.features`
3. For each Feature, reads `feature.geometry.type`
4. For `LineString`, connects the `coordinates` array with a polyline
5. Uses `[lon, lat]` order correctly (Leaflet knows GeoJSON coordinate convention)

**The `properties` object** (`total_distance_km`, `node_count`) appears in the file and could be used to display stats in the UI's `<span id="stats">` element.

---

## 8. The Complete Output Pipeline

```
A* finds path (dense node IDs):
path = [0, 1, 2, 3, 4, 5]
           │
           │  GeoJSONExporter::totalDistance()
           │  Σ haversine(nodes[i], nodes[i+1])
           ▼
dist_km = 1.247 km
           │
           │  GeoJSONExporter::toGeoJSON()
           │  Build JSON string with ostringstream
           ▼
┌─────────────────────────────────────────────────────┐
│ {                                                   │
│   "type": "FeatureCollection",                     │
│   "features": [{                                   │
│     "type": "Feature",                             │
│     "properties": {                                │
│       "total_distance_km": 1.247,                  │
│       "node_count": 6                              │
│     },                                             │
│     "geometry": {                                  │
│       "type": "LineString",                        │
│       "coordinates": [                             │
│         [87.3105, 22.3149],   ← [lon, lat]        │
│         [87.3112, 22.3155],                       │
│         ...                                        │
│       ]                                            │
│     }                                              │
│   }]                                               │
│ }                                                  │
└─────────────────────────────────────────────────────┘
           │
           │  GeoJSONExporter::toFile("output/route.geojson")
           │  std::ofstream writes to disk
           ▼
output/route.geojson  (file on disk)
           │
           │  User opens visualizer/map.html in browser
           │  Uploads route.geojson via file input
           ▼
Leaflet.js renders route as red line on OpenStreetMap tiles
```

---

## 9. GeoJSON vs Other Geographic Formats

| Format | Type | Human Readable | Browser Native | Notes |
|--------|------|----------------|----------------|-------|
| **GeoJSON** ✓ | Text (JSON) | Yes | Yes (via Leaflet/Mapbox) | Your choice — universal |
| WKT | Text | Yes | No | Well-Known Text — PostGIS, QGIS |
| WKB | Binary | No | No | Well-Known Binary — compact |
| GPX | XML | Yes | No | GPS exchange — used by Garmin |
| KML | XML | Yes | Partial | Google Earth/Maps format |
| Shapefile | Binary | No | No | ArcGIS format — multiple files |
| TopoJSON | Text (JSON) | Partially | Yes | Smaller than GeoJSON (shared boundaries) |
| PBF | Binary | No | No | OSM native binary format |

GeoJSON is the best choice for web mapping because:
1. Any JavaScript can parse it (`JSON.parse()`)
2. All major mapping libraries support it natively
3. It's human-readable for debugging
4. It's a stable, widely-adopted standard (RFC 7946)

---

## 10. Validating Your GeoJSON Output

When debugging, you can validate your `route.geojson` using these online tools:

### geojson.io
- **URL:** https://geojson.io
- Paste or upload your `.geojson` file → instantly see it on a map
- Highlights syntax errors
- Great for visual debugging

### GeoJSON Lint
- **URL:** https://geojsonlint.com
- Validates against the RFC 7946 specification
- Reports exact errors

**Common issues to check:**
- ✓ Coordinates are `[longitude, latitude]` (NOT `[latitude, longitude]`)
- ✓ No trailing comma after last coordinate pair
- ✓ All strings use double quotes (not single quotes)
- ✓ Numbers have no quotes around them (`22.3149` not `"22.3149"`)
- ✓ `type` field values are exactly `"FeatureCollection"`, `"Feature"`, `"LineString"` (case-sensitive)

---

## 11. Quick Reference Cheat Sheet

```
GEOJSON STRUCTURE                    YOUR PROJECT
──────────────────────────────────────────────────────────────────
FeatureCollection                    Root object of route.geojson
  └── features[]                     Array with one Feature
       └── Feature                   The route Feature
            ├── properties{}         total_distance_km, node_count
            └── geometry{}           LineString
                 └── coordinates[]   [[lon,lat], [lon,lat], ...]
──────────────────────────────────────────────────────────────────
COORDINATE ORDER   [longitude, latitude]      NEVER [lat, lon]!
──────────────────────────────────────────────────────────────────
YOUR CODE          C++ OUTPUT                 JSON MEANING
──────────────────────────────────────────────────────────────────
path[i]            dense node ID              index into nodes[]
nodes[path[i]].lon 87.310500                  X coordinate (East-West)
nodes[path[i]].lat 22.314900                  Y coordinate (North-South)
std::ostringstream builds JSON string          in-memory text buffer
std::ofstream      writes to output/route.geojson  disk file
Leaflet L.geoJSON  renders as polyline on map
──────────────────────────────────────────────────────────────────
```

---

*Previous: [02 — XML Format & pugixml Library](./02_XML_and_pugixml.md)*
*Next: [04 — Graphs, Adjacency Lists & ID Compression](./04_graph_and_IDMapper.md)*
