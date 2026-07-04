# 06 — include/osm/Haversine.hpp

**Source file:** [include/osm/Haversine.hpp](../../include/osm/Haversine.hpp)
**Complexity:** O(1) — fixed number of arithmetic operations
**Role:** Computes the great-circle (shortest surface) distance between two geographic coordinates. Used for both computing edge weights during graph construction and as the A* heuristic during pathfinding.

---

## Part 0 — Prerequisites: The Math

### Why not Euclidean (Pythagorean) Distance?

If point A is at (22.3149, 87.3105) and B is at (22.3185, 87.3145), the naive Euclidean distance would be:
```text
sqrt((22.3185 - 22.3149)² + (87.3145 - 87.3105)²) = sqrt(0.0036² + 0.0040²) ≈ 0.00539
```
This result is in *degrees*, not kilometers, and assumes the Earth is flat — fine for tiny distances but increasingly wrong as scale grows.

### The Haversine Formula

Treats the Earth as a sphere of radius R = 6371 km.

```text
a = sin²(Δlat/2) + cos(lat₁) × cos(lat₂) × sin²(Δlon/2)
c = 2 × arcsin(√a)
d = R × c
```

Where:
- `Δlat` = difference in latitudes (in radians)
- `Δlon` = difference in longitudes (in radians)
- `c` = central angle between the two points (in radians)
- `d` = arc length (distance along Earth's surface, in km)

### Admissibility as A* Heuristic

An A* heuristic is **admissible** if it *never overestimates* the true cost. The Haversine distance is the **minimum possible** distance between two points on Earth — the straight-line great-circle path. Any real road must be at least this long (roads curve and detour). Therefore `h(n) ≤ true_distance(n, goal)` always holds → A* with Haversine is guaranteed to find the optimal path.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include <cmath>
```
`<cmath>` is the **standard math library header**, providing `std::sin`, `std::cos`, `std::asin`, `std::sqrt`, and the constant `M_PI`.

```cpp
namespace osm {
```
**User-defined namespace.** Everything in this file lives under `osm::`.

```cpp
struct GeoNode {
    long long osm_id;
    double    lat;
    double    lon;
};
```
**User-defined struct.** A `GeoNode` packs the three essential fields of an OSM node: its 64-bit ID, latitude, and longitude (all in decimal degrees). It is defined here because `Haversine.hpp` is the foundational geographic header — both `OSMParser.hpp` and `GeoJSONExporter.hpp` include this file to get the `GeoNode` type.

```cpp
namespace haversine {
```
**User-defined nested namespace.** By nesting inside `osm::haversine`, the full qualified name of the function becomes `osm::haversine::distance(...)` — clearly scoped and unambiguous.

```cpp
constexpr double EARTH_RADIUS_KM = 6371.0;
constexpr double DEG_TO_RAD      = M_PI / 180.0;
```
**`constexpr`** means these values are computed at *compile time* and embedded directly into the binary as constants. `constexpr` is preferred over `#define` because it is type-safe and obeys scoping rules. `M_PI` is a **standard math constant** (≈ 3.14159265...) provided by `<cmath>`.

```cpp
inline double distance(double lat1, double lon1, double lat2, double lon2) {
```
**User-defined function.** `inline` tells the compiler to consider substituting the function body directly at the call site instead of generating a function call — this avoids overhead for this simple O(1) computation. The four parameters are input coordinates in decimal degrees (e.g., lat=22.3149, lon=87.3105).

```cpp
    double phi1 = lat1 * DEG_TO_RAD;
    double phi2 = lat2 * DEG_TO_RAD;
```
**Step 1: Degrees → Radians.** `std::sin` and `std::cos` expect radians. Multiplying degrees by `π/180` converts units. `phi` (φ) is the traditional symbol for latitude in spherical coordinates.

```cpp
    double dphi    = (lat2 - lat1) * DEG_TO_RAD;
    double dlambda = (lon2 - lon1) * DEG_TO_RAD;
```
**Step 2: Deltas in radians.** `dphi` = change in latitude, `dlambda` = change in longitude. `lambda` (λ) is the traditional symbol for longitude.

```cpp
    double a = std::sin(dphi / 2.0) * std::sin(dphi / 2.0) +
               std::cos(phi1) * std::cos(phi2) *
               std::sin(dlambda / 2.0) * std::sin(dlambda / 2.0);
```
**Step 3: Haversine formula.** `std::sin` and `std::cos` are **built-in trig functions** (from `<cmath>`). `sin²(x/2)` is written as `std::sin(x/2.0) * std::sin(x/2.0)` because C++ has no built-in `pow` that's optimized for squaring. The `sin²(θ/2)` form (the "haversine" function) is numerically stable even when the two points are nearly antipodal.

```cpp
    double c = 2.0 * std::asin(std::sqrt(a));
```
**Step 4: Central angle.** `std::sqrt` computes √a, `std::asin` (arcsin) converts it to the central angle `c` in radians. Both are **built-in functions** from `<cmath>`.

```cpp
    return EARTH_RADIUS_KM * c;
```
**Step 5: Arc length.** Multiplying the central angle (in radians) by Earth's radius gives the surface distance in kilometers.

```cpp
inline double distance(const GeoNode& a, const GeoNode& b) {
    return distance(a.lat, a.lon, b.lat, b.lon);
}
```
**User-defined overload.** A convenience wrapper that accepts two `GeoNode` structs directly instead of four separate `double` values. Used extensively in `OSMParser.cpp` and as the A* heuristic lambda.

---

## Part 2 — Worked Example: Two Adjacent KGP Nodes

Nodes 1001 (22.3149, 87.3105) and 1002 (22.3155, 87.3112):

```text
phi1 = 22.3149 × π/180 = 0.38944 rad
phi2 = 22.3155 × π/180 = 0.38945 rad
dphi    = 0.0006 × π/180 = 0.00001047 rad
dlambda = 0.0007 × π/180 = 0.00001222 rad

a = sin²(0.00001047/2) + cos(0.38944) × cos(0.38945) × sin²(0.00001222/2)
  ≈ (5.24×10⁻¹²) + (0.9259 × 0.9259 × 9.27×10⁻¹²)
  ≈ 1.32×10⁻¹¹

c = 2 × arcsin(√(1.32×10⁻¹¹)) ≈ 0.0000230 rad

d = 6371 × 0.0000230 ≈ 0.0857 km = ~86 metres
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `constexpr` constants | Computed at compile time; type-safe alternative to `#define` |
| Two overloads | Takes either 4 doubles or 2 GeoNodes — caller chooses convenience |
| Admissible heuristic | Never overestimates → A* is guaranteed optimal |
| `inline` functions | Avoids function call overhead for this hot path |
| O(1) complexity | Fixed number of trig ops regardless of graph size |
