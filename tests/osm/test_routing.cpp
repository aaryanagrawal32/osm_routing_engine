#include <gtest/gtest.h>
#include "OSMParser.hpp"
#include "AStar.hpp"
#include "GeoJSONExporter.hpp"

using namespace osm;
using namespace algorithms;

class RoutingTest : public ::testing::Test {
protected:
    Graph<int, double> graph;
    std::vector<GeoNode> nodes;
    IDMapper mapper;

    void SetUp() override {
        // Parse the sample file once for all tests in this fixture
        OSMParser::parse("../../../data/sample.osm", graph, nodes, mapper);
    }
};

// TC1: Route found between connected nodes
TEST_F(RoutingTest, FindsPathBetweenConnectedNodes) {
    int src_dense = mapper.getDense(1001);
    int dst_dense = mapper.getDense(1008);
    
    auto heuristic = [this](int a, int b) -> double {
        return haversine::distance(nodes[a], nodes[b]);
    };
    
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    EXPECT_FALSE(result.path.empty());
    EXPECT_GT(result.nodesVisited, 0);
}

// TC2: Route returns empty for unreachable destination
TEST_F(RoutingTest, EmptyPathForUnreachable) {
    int src_dense = mapper.getDense(1001);
    // 9999 is disconnected. We simulate trying to route to a node not in the graph
    // Wait, 9999 is not parsed into mapper because it has no ways! 
    // Let's just pick an arbitrary node ID not in the graph.
    int dst_dense = 99999; 
    
    auto heuristic = [this](int a, int b) -> double {
        // Mock heuristic, won't be called if node doesn't exist
        return 0.0;
    };
    
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    EXPECT_TRUE(result.path.empty());
    EXPECT_EQ(result.nodesVisited, 0);
}

// TC3: Path starts at source and ends at destination
TEST_F(RoutingTest, PathStartsAndEndsCorrectly) {
    int src_dense = mapper.getDense(1001);
    int dst_dense = mapper.getDense(1008);
    
    auto heuristic = [this](int a, int b) -> double {
        return haversine::distance(nodes[a], nodes[b]);
    };
    
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    ASSERT_FALSE(result.path.empty());
    EXPECT_EQ(result.path.front(), src_dense);
    EXPECT_EQ(result.path.back(), dst_dense);
}

// TC4: Path is valid (each consecutive pair shares an edge)
TEST_F(RoutingTest, PathIsValid) {
    int src_dense = mapper.getDense(1001);
    int dst_dense = mapper.getDense(1008);
    
    auto heuristic = [this](int a, int b) -> double {
        return haversine::distance(nodes[a], nodes[b]);
    };
    
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    ASSERT_FALSE(result.path.empty());
    
    for (size_t i = 0; i < result.path.size() - 1; i++) {
        EXPECT_TRUE(graph.hasEdge(result.path[i], result.path[i+1]));
    }
}

// TC5: Total distance is positive
TEST_F(RoutingTest, TotalDistanceIsPositive) {
    int src_dense = mapper.getDense(1001);
    int dst_dense = mapper.getDense(1008);
    
    auto heuristic = [this](int a, int b) -> double {
        return haversine::distance(nodes[a], nodes[b]);
    };
    
    auto result = astar(graph, src_dense, dst_dense, heuristic);
    ASSERT_FALSE(result.path.empty());
    
    double d = GeoJSONExporter::totalDistance(result.path, nodes);
    EXPECT_GT(d, 0.0);
}
