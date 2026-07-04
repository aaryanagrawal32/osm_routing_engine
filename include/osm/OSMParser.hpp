#pragma once

#include <string>
#include <vector>
#include "Graph.hpp"
#include "IDMapper.hpp"
#include "Haversine.hpp"
#include <pugixml.hpp>

namespace osm {

class OSMParser {
public:
    /**
     * @brief Parse an .osm XML file and build a Graph.
     *
     * Steps performed internally:
     *   1. Load XML with pugixml
     *   2. Extract all <node> elements → store in node_map
     *   3. Extract all <way> elements with highway tag → create edges
     *   4. For each way: compute Haversine distance between consecutive nodes
     *   5. Compress OSM IDs → dense indices via IDMapper
     *   6. Build Graph<int, double> with dense indices as NodeType
     *
     * @param filepath  Path to .osm file
     * @param graph     Output graph (will be cleared and rebuilt)
     * @param nodes     Output vector of GeoNodes (index = dense ID)
     * @param mapper    Output IDMapper (for converting osm_id ↔ dense_id)
     *
     * @throws std::runtime_error if file not found or XML malformed
     * @throws std::runtime_error if no highway ways found in file
     *
     * Time complexity: O(N + E) where N = nodes, E = way segments
     */
    static void parse(
        const std::string&        filepath,
        Graph<int, double>&       graph,
        std::vector<GeoNode>&     nodes,
        IDMapper&                 mapper
    );

private:
    /**
     * @brief Check if a <way> element represents a road.
     *
     * OSM ways include roads, rivers, buildings, etc.
     * Only highway ways should become graph edges.
     * Check for: <tag k="highway" v="..."/>
     */
    static bool isHighway(const pugi::xml_node& way);

    /**
     * @brief Check if a highway is bidirectional (two-way road).
     *
     * Look for: <tag k="oneway" v="yes"/>
     * Most roads are bidirectional unless tagged oneway.
     */
    static bool isOneway(const pugi::xml_node& way);
};

} // namespace osm
