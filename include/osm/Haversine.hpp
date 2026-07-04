#pragma once

#include <cmath>

namespace osm {

/**
 * @brief Stores geographic data for a single OSM node.
 *
 * An OSM <node> element contains a unique ID, latitude, and longitude.
 * Example XML: <node id="123456" lat="22.3149" lon="87.3105"/>
 */
struct GeoNode {
    long long osm_id;   // Original 64-bit OSM ID (NOT used as array index)
    double    lat;      // Latitude in decimal degrees
    double    lon;      // Longitude in decimal degrees
};

namespace haversine {

constexpr double EARTH_RADIUS_KM = 6371.0;
constexpr double DEG_TO_RAD      = M_PI / 180.0;

/**
 * @file Haversine.hpp
 * @brief Great-circle distance between two lat/lon points.
 *
 * WHY NOT EUCLIDEAN (Pythagorean) DISTANCE?
 * On small scales (< 1km), Euclidean is fine.
 * On larger scales, the Earth's curvature matters significantly.
 * Example: Straight-line distance NYC to London is ~5,570 km Euclidean
 * but the actual flying distance (great circle) is ~5,540 km.
 * For city-scale routing, Haversine gives accurate edge weights.
 *
 * THE FORMULA:
 *
 *   a = sin²(Δlat/2) + cos(lat1) × cos(lat2) × sin²(Δlon/2)
 *   c = 2 × arcsin(√a)
 *   d = R × c
 *
 * Where R = 6371.0 km (Earth's mean radius)
 *
 * WHY IT'S ADMISSIBLE AS A* HEURISTIC:
 * The Haversine distance is the SHORTEST possible path between two
 * points on Earth's surface (great circle). Any road path will be
 * >= this distance. Therefore it never overestimates → admissible.
 * Admissible heuristic → A* is guaranteed to find optimal path.
 */

/**
 * @brief Compute Haversine distance between two coordinate pairs.
 *
 * @param lat1 First point latitude (decimal degrees)
 * @param lon1 First point longitude (decimal degrees)
 * @param lat2 Second point latitude (decimal degrees)
 * @param lon2 Second point longitude (decimal degrees)
 * @return Distance in kilometers
 *
 * Time complexity: O(1) — fixed number of trig operations
 */
inline double distance(double lat1, double lon1, double lat2, double lon2) {
    // Step 1: Convert degrees to radians
    // WHY: std::sin, std::cos work in radians, not degrees
    double phi1 = lat1 * DEG_TO_RAD;
    double phi2 = lat2 * DEG_TO_RAD;

    // Step 2: Compute deltas
    double dphi    = (lat2 - lat1) * DEG_TO_RAD;
    double dlambda = (lon2 - lon1) * DEG_TO_RAD;

    // Step 3: Haversine formula
    // WHY sin²(x/2): This is the haversine function hav(θ) = sin²(θ/2)
    // It avoids numerical instability near antipodal points
    double a = std::sin(dphi / 2.0) * std::sin(dphi / 2.0) +
               std::cos(phi1) * std::cos(phi2) *
               std::sin(dlambda / 2.0) * std::sin(dlambda / 2.0);

    // Step 4: Central angle
    double c = 2.0 * std::asin(std::sqrt(a));

    // Step 5: Arc length
    return EARTH_RADIUS_KM * c;
}

/**
 * @brief Overload accepting GeoNode structs directly.
 * Convenience wrapper for use in parser and A* heuristic.
 */
inline double distance(const GeoNode& a, const GeoNode& b) {
    return distance(a.lat, a.lon, b.lat, b.lon);
}

} // namespace haversine

} // namespace osm
