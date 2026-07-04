# 05 — apps/routing/main_routing.cpp

**Source file:** [apps/routing/main_routing.cpp](../../apps/routing/main_routing.cpp)
**Role:** The command-line entry point that ties all project components together into one executable routing pipeline. Parses CLI arguments, runs each stage in sequence, and prints progress with timing.

---

## Part 0 — Prerequisites

| Concept | What it means |
|---|---|
| `argc`, `argv` | `argc` = number of command-line arguments (including program name); `argv` = array of C-string arguments |
| `std::stoll` | Built-in function (from `<string>`) — parses a string to `long long`; throws if invalid |
| `std::filesystem::create_directories` | Built-in C++17 function — creates a directory path (including parents) if it doesn't exist |
| Lambda capture `[&nodes]` | Captures the `nodes` vector by reference, so the lambda can use it without copying |
| `using namespace` | Imports all names from a namespace into scope (valid in `.cpp` files, never in headers) |

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include "Timer.hpp"
#include "OSMParser.hpp"
#include "AStar.hpp"
#include "GeoJSONExporter.hpp"
```
Four project headers are included via their base names (no path prefix needed because CMake configured the include directories). `<filesystem>` provides `std::filesystem::create_directories`.

```cpp
using namespace osm;
using namespace algorithms;
```
Brings `OSMParser`, `GeoNode`, `IDMapper`, `GeoJSONExporter` (from `osm::`) and `astar`, `AStarResult` (from `algorithms::`) into scope. `using namespace` in `.cpp` files is acceptable.

```cpp
void printUsage() {
    std::cout << "Usage: osm_router <osm_file> <source_osm_id> <dest_osm_id>\n";
    std::cout << "Example: ./osm_router data/sample.osm 1001 1008\n";
}
```
**User-defined helper function.** Prints usage instructions to stdout. Called when argument count is wrong.

```cpp
int main(int argc, char* argv[]) {
    if (argc != 4) {
        printUsage();
        return 1;
    }
```
`argc != 4` checks for exactly 3 user arguments (argv[0] = program name, argv[1] = filepath, argv[2] = src, argv[3] = dst). Returning `1` from `main` signals failure to the shell.

```cpp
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
```
`std::stoll` — **built-in function** converting `char*` to `long long`. It throws `std::invalid_argument` if the string is not a number (e.g., user accidentally typed `"abc"`), and `std::out_of_range` if the number is too large. The `catch` block handles both.

```cpp
    Timer timer;
    Timer total_timer;
```
Two **user-defined** `Timer` objects. Both start ticking at construction. `timer` will be reset between stages; `total_timer` measures the full pipeline duration.

```cpp
    // Stage 1: Parse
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
    std::cout << "      Time:  " << timer.elapsed_ms() << " ms\n";
```
Declares three output containers then calls `OSMParser::parse` to fill them. If the file is missing or malformed, `parse` throws and we print the error and exit. `timer.elapsed_ms()` reports parsing time.

```cpp
    // Stage 2: Validate IDs
    if (!mapper.contains(source_id) || !mapper.contains(dest_id)) {
        std::cerr << "Error: Source or Destination ID not found in the graph.\n";
        std::cerr << "Tip: Ensure the node is part of a routable highway way.\n";
        return 1;
    }
    int dense_src = mapper.getDense(source_id);
    int dense_dst = mapper.getDense(dest_id);
```
Checks that both user-supplied OSM IDs were seen during parsing (i.e., they belong to highway ways). If valid, converts them to dense IDs for use in A*.

```cpp
    // Stage 3: Heuristic Setup
    auto heuristic = [&nodes](int a, int b) {
        return haversine::distance(nodes[a], nodes[b]);
    };
```
**Lambda bridge pattern.** `auto heuristic = [&nodes](...) { ... }` creates a closure — a function that captures `nodes` by reference. This is how we connect the `haversine::distance` function (which takes `GeoNode`s) to the A* interface (which takes `int` dense IDs). The lambda looks up coordinates for each dense ID from the `nodes` array.

```cpp
    // Stage 4: A* Search
    timer.reset();
    AStarResult astar_res = astar(graph, dense_src, dense_dst, heuristic);
    if (astar_res.path.empty()) {
        std::cerr << "Error: No path found.\n";
        std::cerr << "The nodes may be in disconnected segments of the road network.\n";
        return 1;
    }
```
`timer.reset()` restarts the timer for A*-specific measurement. `astar(...)` is the **user-defined** pathfinding function. An empty path means nodes are in separate connected components.

```cpp
    // Stage 5: Export
    std::filesystem::create_directories("output");
    std::string out_file = "output/route.geojson";
    GeoJSONExporter::toFile(astar_res.path, nodes, out_file);
```
`std::filesystem::create_directories` — **built-in C++17 function** that creates the `output/` directory if it doesn't exist (silently does nothing if it already exists). `toFile` writes the GeoJSON to disk.

```cpp
    double total_km = GeoJSONExporter::totalDistance(astar_res.path, nodes);
    std::cout << "Total Distance: " << total_km << " km\n";
    std::cout << "Total Time:     " << total_timer.elapsed_ms() << " ms\n";
    return 0;
```
Final summary output. `return 0` signals success to the shell.

---

## Part 2 — Worked Example: Running `./osm_router data/sample.osm 1001 1008`

```text
argc=4, argv=["osm_router", "data/sample.osm", "1001", "1008"]
filepath="data/sample.osm"
source_id=1001, dest_id=1008

Parse → graph(8 nodes, 12 edges), nodes[0..7], mapper(8 entries)
Validate → mapper.contains(1001)=true, mapper.contains(1008)=true
            dense_src=0, dense_dst=7
A* → path=[0,1,2,3,4,5,6,7], nodesVisited=8
Export → output/route.geojson written
Total Distance: 0.575 km
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `argc`/`argv` | Standard C++ mechanism for CLI arguments |
| `std::stoll` | Safe string-to-integer conversion with exception on bad input |
| Lambda bridge | Connects Haversine (takes GeoNodes) to A* (takes dense int IDs) |
| `std::filesystem` | C++17 — cross-platform directory creation |
| Staged error handling | Each pipeline stage has its own try/catch with descriptive messages |
