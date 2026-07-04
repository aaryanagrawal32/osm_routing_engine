#include <gtest/gtest.h>
#include "Graph.hpp"

// TC1: addNode + hasNode
TEST(Graph, AddAndHasNode) {
    Graph<int,double> g;
    g.addNode(1);
    EXPECT_TRUE(g.hasNode(1));
    EXPECT_FALSE(g.hasNode(2));
}

// TC2: addEdge creates bidirectional edge by default
TEST(Graph, AddEdgeBidirectional) {
    Graph<int,double> g;
    g.addEdge(1, 2, 5.0);
    EXPECT_TRUE(g.hasEdge(1, 2));
    EXPECT_TRUE(g.hasEdge(2, 1));
}

// TC3: addEdge with bidirectional=false creates a one-way edge
TEST(Graph, AddEdgeOneway) {
    Graph<int,double> g;
    g.addEdge(1, 2, 5.0, /*bidirectional=*/false);
    EXPECT_TRUE(g.hasEdge(1, 2));
    EXPECT_FALSE(g.hasEdge(2, 1));
}

// TC4: nodeCount and edgeCount track correctly
TEST(Graph, CountsAreCorrect) {
    Graph<int,double> g;
    g.addEdge(1, 2, 1.0);
    g.addEdge(2, 3, 1.0);
    EXPECT_EQ(g.nodeCount(), 3);
    EXPECT_EQ(g.edgeCount(), 4);  // 2 bidirectional edges = 4 directed entries
}
