#pragma once

#include <vector>
#include <string>
#include "Haversine.hpp" // for GeoNode

namespace osm {

class GeoJSONExporter {
public:
    /**
     * @brief Computes the total path distance.
     * 
     * @param path Vector of dense node IDs in the route.
     * @param nodes The full vector of GeoNodes containing lat/lon coordinates.
     * @return double Total distance in kilometers.
     */
    static double totalDistance(const std::vector<int>& path, const std::vector<GeoNode>& nodes);

    /**
     * @brief Converts the routing path to a GeoJSON string.
     * 
     * Creates a standard GeoJSON FeatureCollection containing a single LineString.
     * CRITICAL: GeoJSON requires coordinates in [longitude, latitude] order!
     * 
     * @param path Vector of dense node IDs in the route.
     * @param nodes The full vector of GeoNodes containing lat/lon coordinates.
     * @return std::string The GeoJSON representation.
     * @throws std::invalid_argument if path is empty.
     */
    static std::string toGeoJSON(const std::vector<int>& path, const std::vector<GeoNode>& nodes);

    /**
     * @brief Writes the routing path GeoJSON to a file on disk.
     * 
     * @param path Vector of dense node IDs in the route.
     * @param nodes The full vector of GeoNodes containing lat/lon coordinates.
     * @param filename Path to save the GeoJSON file.
     */
    static void toFile(const std::vector<int>& path, const std::vector<GeoNode>& nodes, const std::string& filename);
};

} // namespace osm
