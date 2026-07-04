# 06 — tests/osm/test_routing.cpp

**Source file:** [tests/osm/test_routing.cpp](../../tests/osm/test_routing.cpp)
**Role:** End-to-end integration tests for the complete A* routing pipeline — from parsing the OSM file to verifying the mathematical properties of the computed path.

---

## Part 0 — GoogleTest Test Fixture (`TEST_F`)

This file uses a **test fixture** — a class that shares setup code across multiple tests.

### Why do we need this fixture?
If we didn't have a fixture, every single test case would have to manually declare the graph, nodes, mapper, and call `OSMParser::parse(...)`. For 5 test cases, you would have to copy-paste the exact same parsing setup 5 times, making the file massive and hard to maintain.

By creating a fixture, GoogleTest handles the setup automatically:

```cpp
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
```

- **`::testing::Test`** — the built-in GoogleTest base class all fixtures inherit from.
- **`protected:`** — member variables here are automatically handed to every test.
- **`void SetUp() override`** — a built-in virtual method called by GoogleTest *before every single test case begins*. The graph is parsed and ready before the test even starts!

Tests using a fixture use `TEST_F(FixtureName, CaseName)` instead of `TEST(...)`. The `F` stands for "Fixture", telling GoogleTest to build the `RoutingTest` object and run `SetUp()` first.

**Lambda heuristic** (repeated in each test):
```cpp
auto heuristic = [this](int a, int b) -> double {
    return haversine::distance(nodes[a], nodes[b]);
};
```
`[this]` captures `this` pointer, giving access to the fixture's `nodes` member inside the lambda.

---

## Part 1 — Test-by-Test Walkthrough

### TC1: `RoutingTest.FindsPathBetweenConnectedNodes`
```cpp
auto result = astar(graph, src_dense, dst_dense, heuristic);
EXPECT_FALSE(result.path.empty());
EXPECT_GT(result.nodesVisited, 0);
```
**What it tests:** The happy path — nodes 1001 and 1008 are connected through the road network, so A* must find a non-empty path. `nodesVisited > 0` confirms the search actually expanded some nodes (wasn't a trivial no-op).

### TC2: `RoutingTest.EmptyPathForUnreachable`
```cpp
int dst_dense = 99999;  // not in graph
auto result = astar(graph, src_dense, dst_dense, heuristic);
EXPECT_TRUE(result.path.empty());
EXPECT_EQ(result.nodesVisited, 0);
```
**What it tests:** Graceful failure — A* must return an empty path when the destination doesn't exist in the graph. `nodesVisited == 0` confirms the early-exit guard (`!graph.hasNode(dst)`) worked correctly.

### TC3: `RoutingTest.PathStartsAndEndsCorrectly`
```cpp
ASSERT_FALSE(result.path.empty());    // Stop the test if path is empty
EXPECT_EQ(result.path.front(), src_dense);
EXPECT_EQ(result.path.back(), dst_dense);
```
**What it tests:** The endpoints of the returned path match the requested source and destination. `ASSERT_FALSE` (note: `ASSERT_`, not `EXPECT_`) is fatal — if the path is empty, the test stops immediately so `front()` / `back()` don't crash on an empty vector. `result.path.front()` / `.back()` are **built-in `std::vector` methods** returning the first/last element.

### TC4: `RoutingTest.PathIsValid`
```cpp
for (size_t i = 0; i < result.path.size() - 1; i++) {
    EXPECT_TRUE(graph.hasEdge(result.path[i], result.path[i+1]));
}
```
**What it tests:** Every consecutive node pair in the path shares a real edge in the graph. This proves the path is not fabricated — every step is a valid road segment. This is the strongest correctness guarantee.

### TC5: `RoutingTest.TotalDistanceIsPositive`
```cpp
double d = GeoJSONExporter::totalDistance(result.path, nodes);
EXPECT_GT(d, 0.0);
```
**What it tests:** The sum of Haversine distances along the route is strictly positive. This cross-validates both the path (it has at least 2 nodes) and the GeoJSONExporter's distance calculation.

---

## Key Takeaways

| Test | What It Guarantees |
|---|---|
| TC1 | Connected route exists and is found |
| TC2 | Unreachable nodes → empty path, no crash |
| TC3 | Endpoints are exactly as requested |
| TC4 | Every hop is a real edge — path is valid |
| TC5 | Route has positive physical distance |
