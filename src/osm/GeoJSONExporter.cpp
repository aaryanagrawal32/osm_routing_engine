#include "GeoJSONExporter.hpp"
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <iomanip>

namespace osm {

double GeoJSONExporter::totalDistance(const std::vector<int>& path, const std::vector<GeoNode>& nodes) {
    if (path.size() < 2) return 0.0;
    
    double dist = 0.0;
    for (size_t i = 0; i < path.size() - 1; i++) {
        dist += haversine::distance(nodes[path[i]], nodes[path[i+1]]);
    }
    return dist;
}

std::string GeoJSONExporter::toGeoJSON(const std::vector<int>& path, const std::vector<GeoNode>& nodes) {
    if (path.empty()) {
        throw std::invalid_argument("Cannot export empty path to GeoJSON");
    }

    double dist_km = totalDistance(path, nodes);

    std::ostringstream ss;
    // Set precision to ensure high accuracy for coordinates
    ss << std::fixed << std::setprecision(6);
    
    ss << "{\n";
    ss << "  \"type\": \"FeatureCollection\",\n";
    ss << "  \"features\": [\n";
    ss << "    {\n";
    ss << "      \"type\": \"Feature\",\n";
    ss << "      \"properties\": {\n";
    ss << "        \"total_distance_km\": " << dist_km << ",\n";
    ss << "        \"node_count\": " << path.size() << "\n";
    ss << "      },\n";
    ss << "      \"geometry\": {\n";
    ss << "        \"type\": \"LineString\",\n";
    ss << "        \"coordinates\": [\n";
    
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
    
    ss << "        ]\n";
    ss << "      }\n";
    ss << "    }\n";
    ss << "  ]\n";
    ss << "}\n";
    
    return ss.str();
}

void GeoJSONExporter::toFile(const std::vector<int>& path, const std::vector<GeoNode>& nodes, const std::string& filename) {
    std::string json = toGeoJSON(path, nodes);
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Could not open file for writing: " + filename);
    }
    out << json;
}

} // namespace osm
