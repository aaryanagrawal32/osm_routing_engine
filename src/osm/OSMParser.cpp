#include "OSMParser.hpp"
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <algorithm>
#include <iostream>

namespace osm {

static const std::unordered_set<std::string> VALID_HIGHWAY_TYPES = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service",
    "motorway_link", "trunk_link", "primary_link",
    "secondary_link", "tertiary_link", "living_street", "road"
};

bool OSMParser::isHighway(const pugi::xml_node& way) {
    // WHY we skip ways without highway tag:
    // OSM ways include rivers, building outlines, coastlines, etc.
    // We only want drivable/walkable roads for routing.
    // The highway tag is the OSM standard for road classification.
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

void OSMParser::parse(
    const std::string& filepath,
    Graph<int, double>& graph,
    std::vector<GeoNode>& nodes,
    IDMapper& mapper
) {
    // WHY we use pugi::xml_document and not std::ifstream:
    // .osm files are XML, not plain text. pugixml gives us proper
    // DOM traversal with O(n) parsing, handling nested tags correctly.
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file(filepath.c_str());

    if (!result) {
        throw std::runtime_error("Failed to parse OSM file: " + std::string(result.description()));
    }

    pugi::xml_node osm_root = doc.child("osm");
    if (!osm_root) {
        throw std::runtime_error("Invalid OSM file: missing <osm> root element");
    }

    // Pass 1: Collect all nodes
    // Problem: A <way> references node IDs. The <node> elements with coordinates may appear AFTER the <way>.
    // Solution: Two-pass parsing. First, read all nodes into a temporary map.
    std::unordered_map<long long, GeoNode> node_map;
    for (pugi::xml_node node = osm_root.child("node"); node; node = node.next_sibling("node")) {
        long long id = node.attribute("id").as_llong();
        double lat = node.attribute("lat").as_double();
        double lon = node.attribute("lon").as_double();
        node_map[id] = GeoNode{id, lat, lon};
    }

    bool has_highways = false;

    // Pass 2: Build graph edges from ways
    for (pugi::xml_node way = osm_root.child("way"); way; way = way.next_sibling("way")) {
        if (!isHighway(way)) {
            continue; // skip rivers, buildings, etc.
        }

        has_highways = true;
        bool oneway = isOneway(way);

        std::vector<long long> ref_sequence;
        for (pugi::xml_node nd = way.child("nd"); nd; nd = nd.next_sibling("nd")) {
            ref_sequence.push_back(nd.attribute("ref").as_llong());
        }

        if (ref_sequence.size() < 2) continue;

        // WHY we compute Haversine between consecutive way nodes:
        // A way like "Main Street" is a sequence of nodes: [A, B, C, D]
        // Each consecutive pair (A-B, B-C, C-D) becomes a graph edge.
        // Distance = Haversine(A.lat, A.lon, B.lat, B.lon)
        for (size_t i = 0; i < ref_sequence.size() - 1; i++) {
            long long osm_u = ref_sequence[i];
            long long osm_v = ref_sequence[i + 1];

            if (node_map.find(osm_u) == node_map.end() || node_map.find(osm_v) == node_map.end()) {
                continue; // missing node reference, skip gracefully
            }

            int dense_u = mapper.getOrCreate(osm_u);
            int dense_v = mapper.getOrCreate(osm_v);

            // Ensure GeoNode vector is large enough
            int max_id = std::max(dense_u, dense_v);
            if (static_cast<int>(nodes.size()) <= max_id) {
                nodes.resize(max_id + 1);
            }
            
            nodes[dense_u] = node_map[osm_u];
            nodes[dense_v] = node_map[osm_v];

            double weight = haversine::distance(node_map[osm_u], node_map[osm_v]);

            // Add edge to the graph (bidirectional depends on 'oneway')
            graph.addEdge(dense_u, dense_v, weight, !oneway);
        }
    }

    if (!has_highways) {
        throw std::runtime_error("No highway ways found in OSM file.");
    }
}

} // namespace osm
