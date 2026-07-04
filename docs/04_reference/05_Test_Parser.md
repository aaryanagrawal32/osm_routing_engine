# 05 — tests/osm/test_parser.cpp

**Source file:** [tests/osm/test_parser.cpp](../../tests/osm/test_parser.cpp)
**Role:** Integration tests for `OSMParser`. Parses the real `data/sample.osm` file and verifies the resulting graph structure, coordinate validity, highway filtering, oneway handling, and edge weight correctness.

---

## Part 0 — Test Fixture Pattern

```cpp
struct ParserResult {
    Graph<int, double> graph;
    std::vector<GeoNode> nodes;
    IDMapper mapper;
};

ParserResult parseFile(const std::string& path) {
    ParserResult res;
    OSMParser::parse(path, res.graph, res.nodes, res.mapper);
    return res;
}
```
A **user-defined helper struct** and **helper function** are defined at file scope to avoid repeating the same three-object setup in every test case. `parseFile` is a factory: call it with a path and get a fully-populated `ParserResult` back.

---

## Part 1 — Test-by-Test Walkthrough

### TC1: `OSMParser.ParsesValidFile`
```cpp
ParserResult res = parseFile("../../../data/sample.osm");
EXPECT_EQ(res.mapper.size(), 8);
EXPECT_EQ(res.graph.nodeCount(), 8);
EXPECT_EQ(res.graph.edgeCount(), 12);
```
**What it tests:** The overall parse output is structurally correct. 8 nodes (1001–1008), 12 directed edges (4 from way2001 bidir + 2 from way2002 oneway + 6 from way2003 bidir).
**Why `"../../../data/sample.osm"`:** Tests run in `build/tests/osm/`, so three `../` levels are needed to reach the project root where `data/` lives.

### TC2: `OSMParser.ThrowsOnMissingFile`
```cpp
EXPECT_THROW(parseFile("nonexistent.osm"), std::runtime_error);
```
**What it tests:** Error handling — a missing file must throw `std::runtime_error` (not crash or return silently). `EXPECT_THROW` — **built-in GoogleTest macro** that passes if the expression throws an exception of the specified type.

### TC3: `OSMParser.AllNodesHaveValidCoordinates`
```cpp
for (const auto& node : res.nodes) {
    if (node.osm_id == 0) continue;
    EXPECT_GE(node.lat, -90.0);
    EXPECT_LE(node.lat, 90.0);
    EXPECT_GE(node.lon, -180.0);
    EXPECT_LE(node.lon, 180.0);
}
```
**What it tests:** All parsed coordinates are within valid geographic ranges (lat ∈ [-90, 90], lon ∈ [-180, 180]). The `osm_id == 0` skip handles the edge case where the `nodes` vector might have empty/zero-initialized slots.

### TC4: `OSMParser.OnlyHighwayWaysAreEdges`
```cpp
EXPECT_FALSE(res.mapper.contains(9999));
```
**What it tests:** The disconnected node 9999 (which has no way reference) was not added to the IDMapper or graph. This indirectly proves the parser skips non-highway ways and ignores unreferenced nodes.

### TC5: `OSMParser.OnewayCreatesDirectedEdge`
```cpp
int u = res.mapper.getDense(1003);
int v = res.mapper.getDense(1004);
EXPECT_TRUE(res.graph.hasEdge(u, v));
EXPECT_FALSE(res.graph.hasEdge(v, u));
```
**What it tests:** The oneway segment 1003→1004 (part of way 2002 with `oneway=yes`) creates exactly one directed edge, not two. The reverse edge (1004→1003) must NOT exist.

### TC6: `OSMParser.EdgeWeightsArePositive`
```cpp
for (int i = 0; i < res.graph.nodeCount(); i++) {
    for (const auto& edge : res.graph.neighbors(i)) {
        EXPECT_GT(edge.weight, 0.0);
    }
}
```
**What it tests:** All Haversine-computed edge weights are strictly positive (> 0). This validates that the Haversine formula produced sensible output and no two consecutive nodes are at the exact same coordinates.

---

## Key Takeaways

| Test | Integration Contract |
|---|---|
| TC1 | Correct node and edge counts after full parse |
| TC2 | Missing file throws — no silent failure |
| TC3 | Coordinate bounds are valid geographic values |
| TC4 | Disconnected/non-highway nodes excluded |
| TC5 | Oneway tag correctly restricts edge direction |
| TC6 | All edge weights are real, positive distances |
