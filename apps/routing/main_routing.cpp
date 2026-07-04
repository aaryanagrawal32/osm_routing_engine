#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include "Timer.hpp"
#include "OSMParser.hpp"
#include "AStar.hpp"
#include "Dijkstra.hpp"
#include "GeoJSONExporter.hpp"

using namespace osm;
using namespace algorithms;

void printUsage() {
    std::cout << "Usage: osm_router <osm_file> <source_osm_id> <dest_osm_id>\n";
    std::cout << "Example: ./osm_router data/sample.osm 1001 1008\n";
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        printUsage();
        return 1;
    }

    std::string filepath = argv[1];
    long long source_id;
    long long dest_id;

    try {
        source_id = std::stoll(argv[2]);
        dest_id = std::stoll(argv[3]);
    } catch (const std::exception&) {
        std::cerr << "Error: Source and destination IDs must be valid numeric OSM IDs.\n";
        return 1;
    }

    std::cout << "========================================\n";
    std::cout << "      OSM ROUTING ENGINE V1.0\n";
    std::cout << "========================================\n";

    Timer timer;
    Timer total_timer;

    // 1. Parsing and Graph Building
    std::cout << "[1/5] Parsing OSM XML...\n";
    Graph<int, double> graph;
    std::vector<GeoNode> nodes;
    IDMapper mapper;

    try {
        OSMParser::parse(filepath, graph, nodes, mapper);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    std::cout << "      Nodes: " << graph.nodeCount() << "\n";
    std::cout << "      Edges: " << graph.edgeCount() << "\n";
    std::cout << "      Time:  " << timer.elapsed_ms() << " ms\n";

    // 2. ID Mapping Check
    std::cout << "[2/5] Validating Source/Dest...\n";
    if (!mapper.contains(source_id) || !mapper.contains(dest_id)) {
        std::cerr << "Error: Source or Destination ID not found in the graph.\n";
        std::cerr << "Tip: Ensure the node is part of a routable highway way.\n";
        return 1;
    }
    int dense_src = mapper.getDense(source_id);
    int dense_dst = mapper.getDense(dest_id);
    std::cout << "      Mapped successfully.\n";

    // 3. Routing Setup
    std::cout << "[3/5] Initializing A* Heuristics...\n";
    // Lambda bridge pattern: encapsulate nodes vector into heuristic
    auto heuristic = [&nodes](int a, int b) {
        return haversine::distance(nodes[a], nodes[b]);
    };
    std::cout << "      Ready.\n";

    // 4. Algorithm Comparison (Dijkstra vs A*)
    std::cout << "[4/5] Executing Search Algorithms...\n";
    
    // Dijkstra
    std::cout << "      --- Dijkstra's Algorithm ---\n";
    timer.reset();
    DijkstraResult dijkstra_res = dijkstra(graph, dense_src, dense_dst);
    std::cout << "      Search Time:   " << timer.elapsed_ms() << " ms\n";
    std::cout << "      Nodes Visited: " << dijkstra_res.nodesVisited << "\n";

    // A*
    std::cout << "      --- A* Search ---\n";
    timer.reset();
    AStarResult astar_res = astar(graph, dense_src, dense_dst, heuristic);
    
    if (astar_res.path.empty()) {
        std::cerr << "Error: No path found between the nodes.\n";
        std::cerr << "The nodes may be in disconnected segments of the road network.\n";
        return 1;
    }
    
    std::cout << "      Search Time:   " << timer.elapsed_ms() << " ms\n";
    std::cout << "      Nodes Visited: " << astar_res.nodesVisited << "\n";
    std::cout << "      Path found! (" << astar_res.path.size() << " nodes)\n";
    
    // Optimization comparison highlight
    double reduction = (double)dijkstra_res.nodesVisited / astar_res.nodesVisited;
    std::cout << "      * A* visited " << reduction << "x fewer nodes than Dijkstra!\n";

    // 5. Export Output
    std::cout << "[5/5] Exporting to GeoJSON...\n";
    std::filesystem::create_directories("output");
    std::string out_file = "output/route.geojson";
    
    try {
        GeoJSONExporter::toFile(astar_res.path, nodes, out_file);
    } catch (const std::exception& e) {
        std::cerr << "Error writing output: " << e.what() << "\n";
        return 1;
    }
    
    double total_km = GeoJSONExporter::totalDistance(astar_res.path, nodes);
    std::cout << "      Saved to: " << out_file << "\n";

    std::cout << "========================================\n";
    std::cout << "Total Distance: " << total_km << " km\n";
    std::cout << "Total Time:     " << total_timer.elapsed_ms() << " ms\n";
    std::cout << "========================================\n";

    return 0;
}
