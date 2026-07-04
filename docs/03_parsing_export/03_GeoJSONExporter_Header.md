# 03 — include/osm/GeoJSONExporter.hpp

**Source file:** [include/osm/GeoJSONExporter.hpp](../../include/osm/GeoJSONExporter.hpp)
**Role:** Declares the public API of the GeoJSON output module. Defines three static utility methods that transform a raw path (list of node IDs) into geographic output formats.

---

## Part 0 — Prerequisites: What is GeoJSON?

GeoJSON is a standard (RFC 7946) for encoding geographic data as JSON. It is supported natively by Leaflet.js, Mapbox, QGIS, and geojson.io.

A GeoJSON `LineString` looks like:
```json
{
  "type": "FeatureCollection",
  "features": [{
    "type": "Feature",
    "geometry": {
      "type": "LineString",
      "coordinates": [
        [87.3105, 22.3149],
        [87.3112, 22.3155]
      ]
    },
    "properties": {
      "total_distance_km": 0.575
    }
  }]
}
```

> **CRITICAL:** GeoJSON coordinates are `[longitude, latitude]` — NOT `[latitude, longitude]`. This is opposite to how most people think of GPS coordinates, and is a very common bug.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include <vector>
#include <string>
#include "Haversine.hpp" // for GeoNode
```
`"Haversine.hpp"` is included specifically for the `GeoNode` struct (which contains `lat`, `lon`, and `osm_id`). The exporter needs it to look up coordinates for each node in the path.

```cpp
namespace osm {
class GeoJSONExporter {
public:
```
`static`-only class inside `osm::` namespace.

```cpp
    static double totalDistance(const std::vector<int>& path, const std::vector<GeoNode>& nodes);
```
**Declared static method.** Accepts:
- `path` — ordered sequence of dense node IDs (e.g., `[0, 1, 2, 3, 4, 5, 6, 7]`)
- `nodes` — the GeoNode lookup table where `nodes[dense_id]` gives lat/lon

Sums `haversine::distance(nodes[path[i]], nodes[path[i+1]])` for each consecutive pair. Returns total km.

```cpp
    static std::string toGeoJSON(const std::vector<int>& path, const std::vector<GeoNode>& nodes);
```
**Declared static method.** Returns the GeoJSON as a `std::string`. Throws `std::invalid_argument` for an empty path.

```cpp
    static void toFile(const std::vector<int>& path, const std::vector<GeoNode>& nodes, const std::string& filename);
```
**Declared static method.** Calls `toGeoJSON` internally then writes the resulting string to the specified `filename` on disk.

---

## Key Takeaways

| Method | Returns | Throws |
|---|---|---|
| `totalDistance` | `double` km | Never |
| `toGeoJSON` | `std::string` JSON | `std::invalid_argument` if empty path |
| `toFile` | `void` | `std::runtime_error` if file can't be opened |
