# 02 — tests/osm/test_graph.cpp

**Source file:** [tests/osm/test_graph.cpp](../../tests/osm/test_graph.cpp)
**Role:** Unit tests for the `Graph<int, double>` data structure, verifying node insertion, edge insertion (bidirectional and oneway), and counter accuracy.

---

## Part 0 — GoogleTest Macros

| Macro | What it does |
|---|---|
| `TEST(SuiteName, CaseName)` | Defines a standalone test case |
| `EXPECT_TRUE(expr)` | Fails (but continues) if `expr` is false |
| `EXPECT_FALSE(expr)` | Fails if `expr` is true |
| `EXPECT_EQ(a, b)` | Fails if `a != b` |
| `EXPECT_NE(a, b)` | Fails if `a == b` |

`EXPECT_*` macros are **non-fatal** — if they fail, the test continues running the remaining assertions. (Use `ASSERT_*` for fatal checks that should stop the test immediately.)

---

## Part 1 — Test-by-Test Walkthrough

### TC1: `Graph.AddAndHasNode`
```cpp
Graph<int,double> g;
g.addNode(1);
EXPECT_TRUE(g.hasNode(1));
EXPECT_FALSE(g.hasNode(2));
```
**What it tests:** That `addNode` registers the node and `hasNode` accurately reports its presence. The `EXPECT_FALSE(g.hasNode(2))` check ensures the hash map only contains what was explicitly added — no phantom nodes.

### TC2: `Graph.AddEdgeBidirectional`
```cpp
Graph<int,double> g;
g.addEdge(1, 2, 5.0);
EXPECT_TRUE(g.hasEdge(1, 2));
EXPECT_TRUE(g.hasEdge(2, 1));
```
**What it tests:** The default `bidirectional=true` parameter. A single `addEdge` call should create edges in BOTH directions. This is the standard behavior for two-way roads.

### TC3: `Graph.AddEdgeOneway`
```cpp
g.addEdge(1, 2, 5.0, /*bidirectional=*/false);
EXPECT_TRUE(g.hasEdge(1, 2));
EXPECT_FALSE(g.hasEdge(2, 1));
```
**What it tests:** That `bidirectional=false` creates only the forward edge. Critical for the oneway road feature.

### TC4: `Graph.CountsAreCorrect`
```cpp
g.addEdge(1, 2, 1.0);  // → 2 directed edges
g.addEdge(2, 3, 1.0);  // → 2 more directed edges
EXPECT_EQ(g.nodeCount(), 3);
EXPECT_EQ(g.edgeCount(), 4);
```
**What it tests:** That `nodeCount()` and `edgeCount()` track correctly. 2 bidirectional edges = 4 directed entries total. The comment `// 2 bidirectional edges = 4 directed entries` explicitly explains the expected count to readers.

---

## Key Takeaways

| Test | Property Verified |
|---|---|
| TC1 | `addNode` + `hasNode` basic contract |
| TC2 | Default `bidirectional=true` creates both edges |
| TC3 | `bidirectional=false` creates only forward edge |
| TC4 | Counter semantics: each directed edge is counted separately |
