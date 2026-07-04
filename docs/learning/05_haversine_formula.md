# 05 — Haversine Formula & Geographic Distance

> **Context for this project:** Every edge in your routing graph has a **weight** — the real-world distance between two geographic points. That distance is computed using the **Haversine formula**, implemented in `Haversine.hpp`. The same formula is also used as the **heuristic function** in A\*, making it doubly important to understand.

---

## Table of Contents

1. [The Problem — Why Not Just Use Pythagoras?](#1-the-problem--why-not-just-use-pythagoras)
2. [Latitude and Longitude — A Refresher](#2-latitude-and-longitude--a-refresher)
3. [The Haversine Formula — Intuition First](#3-the-haversine-formula--intuition-first)
4. [The Haversine Formula — Full Math](#4-the-haversine-formula--full-math)
5. [Your `Haversine.hpp` — Line-by-Line](#5-your-haversinehpp--line-by-line)
6. [The `GeoNode` Struct](#6-the-geonode-struct)
7. [Why Haversine is Admissible as A\* Heuristic](#7-why-haversine-is-admissible-as-a-heuristic)
8. [Accuracy and Limitations](#8-accuracy-and-limitations)
9. [Quick Reference Cheat Sheet](#9-quick-reference-cheat-sheet)

---

## 1. The Problem — Why Not Just Use Pythagoras?

The **Pythagorean distance** (Euclidean distance) formula works on a flat plane:
```
d = √( (x₂-x₁)² + (y₂-y₁)² )
```

If you treat latitude and longitude as x and y on a flat grid and plug them in:
```
d = √( (lon₂-lon₁)² + (lat₂-lat₁)² )
```

**This is wrong** for several reasons:

1. **The Earth is a sphere, not a flat plane.** Latitude and longitude are *angles*, not linear distances. 1° of longitude at the equator is ~111 km, but 1° of longitude near the poles is just a few meters.

2. **Longitudinal distances shrink near poles.** At latitude 22° (IIT KGP area), 1° of longitude ≈ 103 km, not 111 km.

**Example of the error:**
```
Point A: (22.3149°N, 87.3105°E)
Point B: (22.3155°N, 87.3112°E)

Euclidean on raw degrees:
  d = √((87.3112-87.3105)² + (22.3155-22.3149)²) = 0.000922° — meaningless!

Haversine (correct):
  d ≈ 0.087 km = 87 meters
```

For city-scale routing, the error from using Euclidean coordinates directly is small but meaningful (1–5%). For cross-country routing, it's dramatic.

---

## 2. Latitude and Longitude — A Refresher

```
         North Pole (+90°)
              │
     ─────────┼─────────  ← 90°N
              │
     ─────────┼─────────  ← 22.31°N (IIT KGP)
              │
━━━━━━━━━━━━━━┿━━━━━━━━━━━  ← Equator (0°)
              │
     ─────────┼─────────  ← 90°S
              │
         South Pole (-90°)

West (-180°)  │  East (+180°)
       87.31°E (IIT KGP longitude)
```

**Latitude (lat):**
- North-South position
- Range: -90° (South Pole) to +90° (North Pole)
- 0° = Equator
- 1° of latitude ≈ **111.1 km** everywhere (nearly constant)

**Longitude (lon):**
- East-West position
- Range: -180° to +180°
- 0° = Prime Meridian (through Greenwich, London)
- 1° of longitude = **111.1 × cos(lat) km** (varies with latitude!)
- At IIT KGP (lat=22.31°): 1° longitude ≈ 111.1 × cos(22.31°) ≈ 102.8 km

---

## 3. The Haversine Formula — Intuition First

The **Haversine formula** computes the **great-circle distance** between two points on a sphere — the shortest path along the Earth's surface (as the crow flies).

**Great circle:** The shortest path between two points on a sphere is always an arc along a great circle (a circle whose center is the center of the sphere). For short distances (city scale), this arc is essentially a straight line on the ground.

**Why "Haversine"?** The formula uses the *haversine function*:
```
hav(θ) = sin²(θ/2)
```
This function was created in the 1800s for navigation. It avoids numerical instability that occurs with the standard law of cosines when distances are very small (which is common in city routing).

---

## 4. The Haversine Formula — Full Math

Given two points:
- Point 1: (φ₁, λ₁) = (lat1, lon1) in degrees
- Point 2: (φ₂, λ₂) = (lat2, lon2) in degrees

**Step 1: Convert degrees to radians**
```
φ₁_rad = φ₁ × π/180
φ₂_rad = φ₂ × π/180
Δφ = (φ₂ - φ₁) × π/180      (difference in latitude)
Δλ = (λ₂ - λ₁) × π/180      (difference in longitude)
```

**Step 2: Compute the haversine intermediate value**
```
a = sin²(Δφ/2) + cos(φ₁_rad) × cos(φ₂_rad) × sin²(Δλ/2)
```

**Step 3: Compute the central angle**
```
c = 2 × arcsin(√a)
```

**Step 4: Compute the arc length**
```
d = R × c
```
where R = 6371.0 km (Earth's mean radius)

**Worked example** (node 1001 → node 1002 from sample.osm):
```
lat1=22.3149, lon1=87.3105
lat2=22.3155, lon2=87.3112

Δφ = (22.3155-22.3149) × π/180 = 0.0006 × 0.017453 = 0.00001047 rad
Δλ = (87.3112-87.3105) × π/180 = 0.0007 × 0.017453 = 0.00001222 rad

φ₁ = 22.3149 × π/180 = 0.38947 rad
φ₂ = 22.3155 × π/180 = 0.38948 rad

a = sin²(0.00001047/2) + cos(0.38947)×cos(0.38948)×sin²(0.00001222/2)
  = (5.24e-6)² + (0.9254)² × (6.11e-6)²
  ≈ 2.74e-11 + 3.19e-11
  ≈ 5.93e-11

c = 2 × arcsin(√5.93e-11) = 2 × arcsin(7.70e-6) ≈ 1.540e-5 rad

d = 6371 × 1.540e-5 ≈ 0.0981 km ≈ 98 meters
```

---

## 5. Your `Haversine.hpp` — Line-by-Line

```cpp
constexpr double EARTH_RADIUS_KM = 6371.0;
constexpr double DEG_TO_RAD      = M_PI / 180.0;
```
**`constexpr`:** Computed at compile time, not at runtime. No performance cost. `M_PI` is defined in `<cmath>` as π ≈ 3.14159265358979...

```cpp
inline double distance(double lat1, double lon1, double lat2, double lon2) {
```
**`inline`:** Hints to the compiler to substitute the function body at each call site (like a macro, but type-safe). For a small, hot function called millions of times per routing query, this avoids function call overhead.

```cpp
    double phi1 = lat1 * DEG_TO_RAD;
    double phi2 = lat2 * DEG_TO_RAD;
```
Convert latitudes to radians. `std::sin`, `std::cos`, etc. work in radians, not degrees. `phi` (φ) is the standard symbol for latitude in navigation math.

```cpp
    double dphi    = (lat2 - lat1) * DEG_TO_RAD;
    double dlambda = (lon2 - lon1) * DEG_TO_RAD;
```
`dphi` = Δφ (latitude difference in radians). `dlambda` = Δλ (`lambda` λ is the standard symbol for longitude). These are the angular differences between the two points.

```cpp
    double a = std::sin(dphi / 2.0) * std::sin(dphi / 2.0) +
               std::cos(phi1) * std::cos(phi2) *
               std::sin(dlambda / 2.0) * std::sin(dlambda / 2.0);
```
**The haversine intermediate value `a`.**
- `sin²(Δφ/2)` — the latitude component (North-South contribution)
- `cos(φ₁) × cos(φ₂) × sin²(Δλ/2)` — the longitude component (East-West contribution, scaled by cosines to account for convergence near poles)
- `a` is dimensionless, always in range [0, 1]

```cpp
    double c = 2.0 * std::asin(std::sqrt(a));
```
**Central angle `c` in radians.**
`asin` is the arcsine function (inverse of sin). `sqrt(a)` puts us back in [0,1] range for asin. The `2×` comes from the haversine function definition: `hav(θ) = sin²(θ/2)` → `θ = 2×arcsin(√hav(θ))`.

```cpp
    return EARTH_RADIUS_KM * c;
```
**Arc length = radius × angle.** Since `c` is in radians and `EARTH_RADIUS_KM = 6371`, the result is in kilometers.

```cpp
inline double distance(const GeoNode& a, const GeoNode& b) {
    return distance(a.lat, a.lon, b.lat, b.lon);
}
```
**Convenience overload** that accepts `GeoNode` structs directly. Called in `GeoJSONExporter::totalDistance()` and `OSMParser::parse()`.

---

## 6. The `GeoNode` Struct

```cpp
struct GeoNode {
    long long osm_id;   // Original OSM ID — NOT used as array index
    double    lat;      // Latitude in decimal degrees  (e.g. 22.3149)
    double    lon;      // Longitude in decimal degrees (e.g. 87.3105)
};
```

**Why `double` for lat/lon?**
- GPS coordinates like `22.314900` need ~7 decimal places for 1-meter precision
- `float` gives only ~7 significant digits total — insufficient
- `double` gives ~15-16 significant digits — more than enough
- Earth circumference ≈ 40,075 km → 1 meter precision → need lat/lon accurate to ~0.000009°

**Decimal degrees vs DMS (Degrees-Minutes-Seconds):**
```
OSM decimal:    22.3149° N
DMS equivalent: 22° 18' 53.64" N
```
Decimal degrees are simpler for math. OSM uses them exclusively.

---

## 7. Why Haversine is Admissible as A\* Heuristic

The A\* algorithm requires a **heuristic function** `h(n)` that estimates the cost from node `n` to the destination. For A\* to guarantee finding the optimal (shortest) path, the heuristic must be **admissible**:

> **Admissible:** `h(n) ≤ actual_cost(n, destination)` for all nodes `n`.
>
> In plain English: the heuristic must **never overestimate** the true remaining distance.

**Why Haversine is admissible for road routing:**

The Haversine distance is the **straight-line distance** between two geographic points on Earth's surface (great-circle path). A road path between the same two points must be **at least as long** as this straight-line distance — roads curve, have intersections, and rarely go in a perfectly straight line.

```
Haversine(A, B) ≤ road_path_distance(A, B)

Always true because:
  - Roads cannot be shorter than a straight line
  - Any detour or curve only adds distance
  - Even a perfectly straight road equals the Haversine distance
```

Therefore, Haversine never overestimates → it is admissible → A\* with Haversine heuristic is **guaranteed to find the shortest path**.

**In your `AStar.hpp`:**
```cpp
inline AStarResult astar(
    const Graph<int, double>& graph,
    int src, int dst,
    std::function<double(int, int)> heuristic   // ← The Haversine function
) { ... }
```

Called from your routing app as:
```cpp
auto result = algorithms::astar(graph, src_dense, dst_dense,
    [&nodes](int u, int v) {
        return haversine::distance(nodes[u], nodes[v]);  // h(n) = straight-line
    }
);
```

---

## 8. Accuracy and Limitations

**Haversine accuracy:**
- Assumes Earth is a **perfect sphere** (radius = 6371 km)
- Real Earth is an oblate spheroid (flattened at poles)
- Error: up to ~0.3% for antipodal points, typically <0.1% for city distances
- For routing within a city, this is completely negligible

**More accurate alternatives:**
- **Vincenty formula:** Uses the WGS-84 ellipsoid. Accurate to ~0.5mm. More computationally expensive (iterative). Overkill for routing.
- **Flat Earth approximation:** For distances <1 km, simple `√(Δx² + Δy²)` with degree-to-km conversion is fast and accurate enough. Not used here.

**Why Haversine is the right choice for your project:**
- O(1) constant-time computation (just trig operations)
- ~0.1% error for city distances — irrelevant for routing
- Well-known, well-tested formula
- Correct admissibility for A\* (critical property!)

---

## 9. Quick Reference Cheat Sheet

```
HAVERSINE FORMULA SUMMARY
────────────────────────────────────────────────────────────────
Input:   lat1, lon1, lat2, lon2  (decimal degrees)
Output:  distance in kilometers

Steps:
  1. φ₁, φ₂  ← lat × π/180         (radians)
  2. Δφ       ← (lat2-lat1) × π/180
  3. Δλ       ← (lon2-lon1) × π/180
  4. a        ← sin²(Δφ/2) + cos(φ₁)·cos(φ₂)·sin²(Δλ/2)
  5. c        ← 2·arcsin(√a)
  6. d        ← 6371 × c  (km)
────────────────────────────────────────────────────────────────
YOUR CODE                       MATH SYMBOL
────────────────────────────────────────────────────────────────
lat * DEG_TO_RAD                φ (phi) — latitude in radians
lon * DEG_TO_RAD                λ (lambda) — longitude in radians
EARTH_RADIUS_KM = 6371.0        R — Earth's mean radius
dphi    = Δφ (delta phi)        latitude difference
dlambda = Δλ (delta lambda)     longitude difference
a                               haversine intermediate value [0,1]
c                               central angle in radians
────────────────────────────────────────────────────────────────
ADMISSIBILITY
haversine(A,B) ≤ road_dist(A,B)  → A* finds optimal path  ✓
────────────────────────────────────────────────────────────────
```

---

*Previous: [04 — Graphs & IDMapper](./04_graph_and_IDMapper.md)*
*Next: [06 — A\* Algorithm](./06_astar_algorithm.md)*
