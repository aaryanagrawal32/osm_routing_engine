# 04 — src/osm/GeoJSONExporter.cpp

**Source file:** [src/osm/GeoJSONExporter.cpp](../../src/osm/GeoJSONExporter.cpp)
**Complexity:** O(N) where N = number of nodes in the path
**Role:** Implements the three GeoJSON export methods. Builds the JSON output string using `std::ostringstream` and writes it to disk with `std::ofstream`.

---

## Part 0 — Prerequisites

| Type | What it is |
|---|---|
| `std::ostringstream` | An in-memory string buffer that supports the `<<` operator, just like `std::cout` |
| `std::fixed` | I/O manipulator — forces decimal notation (no scientific notation like `1.23e-5`) |
| `std::setprecision(n)` | I/O manipulator — sets the number of decimal digits to print |
| `std::ofstream` | Output file stream — writes to a file on disk |
| `<<` operator | The stream insertion operator — appends data to the stream |

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#include "GeoJSONExporter.hpp"
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <iomanip>
```
`<sstream>` provides `std::ostringstream`. `<fstream>` provides `std::ofstream`. `<iomanip>` provides `std::fixed` and `std::setprecision`.

```cpp
double GeoJSONExporter::totalDistance(const std::vector<int>& path, const std::vector<GeoNode>& nodes) {
    if (path.size() < 2) return 0.0;
    double dist = 0.0;
    for (size_t i = 0; i < path.size() - 1; i++) {
        dist += haversine::distance(nodes[path[i]], nodes[path[i+1]]);
    }
    return dist;
}
```
Guard `path.size() < 2` handles edge cases (empty path or single node — no segments to measure). The loop sums Haversine distances for each consecutive node pair. `nodes[path[i]]` — `path[i]` is a dense ID; `nodes[dense_id]` gives the `GeoNode` with lat/lon.

```cpp
std::string GeoJSONExporter::toGeoJSON(const std::vector<int>& path, const std::vector<GeoNode>& nodes) {
    if (path.empty()) {
        throw std::invalid_argument("Cannot export empty path to GeoJSON");
    }
    double dist_km = totalDistance(path, nodes);
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(6);
```
**`std::ostringstream ss`** — creates an in-memory string buffer. **`ss << std::fixed << std::setprecision(6)`** — applies two I/O manipulators to the stream: from now on, all `double` values written to `ss` will use fixed-point notation with exactly 6 decimal places (e.g., `87.310500` instead of `87.3105` or `8.7e+01`). This precision is essential for GeoJSON coordinates.

```cpp
    ss << "{\n";
    ss << "  \"type\": \"FeatureCollection\",\n";
    // ... (building JSON structure line by line)
```
The `<<` operator appends each literal string to the buffer. `\"` is an escaped double quote inside a string literal. `\n` is a newline character for human-readable formatting.

```cpp
    for (size_t i = 0; i < path.size(); i++) {
        const auto& node = nodes[path[i]];
        // CRITICAL: GeoJSON requires [longitude, latitude]
        ss << "          [" << node.lon << ", " << node.lat << "]";
        if (i < path.size() - 1) {
            ss << ",\n";
        } else {
            ss << "\n";
        }
    }
```
**The critical coordinate order.** `node.lon` is written before `node.lat` — this is mandatory per the GeoJSON RFC 7946 spec (`[longitude, latitude]`). Most mapping tools silently accept wrong order but display the route on the wrong continent. The `if` avoids a trailing comma after the last coordinate (invalid JSON).

```cpp
    return ss.str();
```
**`ss.str()`** — **built-in `ostringstream` method** that extracts the accumulated string from the buffer and returns it as a `std::string`.

```cpp
void GeoJSONExporter::toFile(const std::vector<int>& path, const std::vector<GeoNode>& nodes, const std::string& filename) {
    std::string json = toGeoJSON(path, nodes);
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Could not open file for writing: " + filename);
    }
    out << json;
}
```
`std::ofstream out(filename)` — opens/creates the file at `filename`. If `out` evaluates to `false` (file couldn't be opened — permissions, bad path, disk full), throws a descriptive error. `out << json` writes the entire GeoJSON string to the file. The file is automatically closed when `out` goes out of scope (RAII).

---

## Part 2 — Worked Example: Output for 2-Node Path

For path `[0, 1]` (nodes 1001→1002):
```json
{
  "type": "FeatureCollection",
  "features": [
    {
      "type": "Feature",
      "properties": {
        "total_distance_km": 0.085700,
        "node_count": 2
      },
      "geometry": {
        "type": "LineString",
        "coordinates": [
          [87.310500, 22.314900],
          [87.311200, 22.315500]
        ]
      }
    }
  ]
}
```

Note: `[87.310500, 22.314900]` is `[longitude, latitude]` — longitude first!

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `std::ostringstream` | Efficient in-memory string building via `<<` |
| `std::fixed` + `std::setprecision(6)` | 6 decimal places ≈ 11cm geographic precision |
| `[lon, lat]` order | RFC 7946 requirement — wrong order is a silent bug |
| RAII file handling | `std::ofstream` closes the file automatically on scope exit |
| Trailing comma guard | Valid JSON forbids a comma after the last array element |
