# OSM Routing Engine — Step-by-Step Spec File

## Project Identity

| Field | Value |
|---|---|
| **Project** | OSM Routing Engine (fully standalone) |
| **New Concepts** | Generic graph data structures, A\* search, XML parsing, geographic coordinates, real-world data |
| **New Math** | Haversine formula, geographic heuristics, admissibility |
| **Total Timeline** | 4 weeks |
| **Prerequisite Knowledge** | Comfortable with C++17 and basic graph traversal concepts (BFS, Dijkstra, A\* at a conceptual level) |

This repo builds everything it needs from scratch, including its own small
generic graph class and A\* implementation — it does not depend on any other
project or repository.

---

## Before You Start — Prerequisite Knowledge Check

Do not begin Week 1 until you can answer ALL of these without notes.
You'll be implementing a graph and A\* search yourself in this project, so
this knowledge needs to be solid first:

### Graph Fundamentals
- [ ] What is the time complexity of `addEdge` in an adjacency-list graph?
- [ ] Why is `unordered_map` usually preferred over `map` for an adjacency list?
- [ ] What is the difference between a directed and an undirected edge?

### BFS / DFS
- [ ] Why does BFS find shortest path on an unweighted graph but DFS doesn't?
- [ ] What breaks if you mark nodes visited on POP instead of PUSH in BFS?

### Dijkstra
- [ ] Why does `greater<>` give a min-heap for `priority_queue`?
- [ ] What is a "stale" priority-queue entry, and how do you handle it?
- [ ] Give an example of a graph where Dijkstra gives the wrong answer.

### A\*
- [ ] What is f(n) = g(n) + h(n), and what does each term mean?
- [ ] What makes a heuristic admissible?
- [ ] Why does A\* visit fewer nodes than an unguided search on geographic graphs?

If you struggled with any of these, spend an hour reviewing basic graph
algorithms (BFS, DFS, Dijkstra, A\*) before proceeding — you'll be building
working versions of several of these yourself in Week 1–2.

---

## New Concepts Introduced in This Project

Before writing a single line, understand these three concepts:

---

### Concept 1: OSM Data Format

OpenStreetMap stores geographic data as XML with three primitive types:

```xml
<!-- NODE: a single geographic point -->
<node id="4294967296" lat="22.3149" lon="87.3105"/>

<!-- WAY: an ordered sequence of nodes (roads, buildings, rivers) -->
<way id="9876543">
  <nd ref="4294967296"/>   ← references node IDs
  <nd ref="4294967297"/>
  <nd ref="4294967298"/>
  <tag k="highway" v="residential"/>  ← key-value metadata
  <tag k="name" v="Main Street"/>
  <tag k="oneway" v="yes"/>
</way>

<!-- RELATION: groups of ways/nodes (bus routes, etc.) — we ignore these -->
<relation .../>
```

**Key insight:** A way is not an edge — it's a SEQUENCE of edges.
Way with nodes [A, B, C, D] creates edges: A→B, B→C, C→D (and reverse if not oneway).

**Why node IDs are huge:**
OSM assigns IDs globally across the entire planet. By 2024, over 9 billion nodes
have been created. IDs are NOT sequential — deleted nodes leave gaps. This is why
you cannot use them as array indices directly.

---

### Concept 2: Geographic Coordinates

```
Latitude (lat):   North-South position, range [-90°, 90°]
                  Positive = North, Negative = South
                  IIT Kharagpur ≈ 22.31°N

Longitude (lon):  East-West position, range [-180°, 180°]
                  Positive = East, Negative = West
                  IIT Kharagpur ≈ 87.31°E
```

**Critical GeoJSON gotcha:**
Standard math: (latitude, longitude) = (y, x)
GeoJSON standard: [longitude, latitude] = [x, y]

GeoJSON reverses the order. This trips up everyone the first time.

```json
// CORRECT GeoJSON coordinate:
[87.3105, 22.3149]   ← [longitude, latitude]

// WRONG (common mistake):
[22.3149, 87.3105]   ← [latitude, longitude] — DO NOT DO THIS
```

---

### Concept 3: Why Haversine (Not Euclidean)

On flat paper, distance between (lat1, lon1) and (lat2, lon2) seems like:
$$d_{wrong} = \sqrt{(\Delta lat)^2 + (\Delta lon)^2}$$

This is wrong for two reasons:
1. Earth is curved — straight line through earth ≠ surface distance
2. Longitude degrees are not equal to latitude degrees in km
   (1° longitude at equator ≈ 111km, but at 60°N ≈ 55km)

Haversine gives the great-circle distance — shortest path on Earth's surface.
For city-scale routing (< 100km), the error vs flat approximation is small
but Haversine is still correct and not expensive (just a few trig calls).

---

## Week-by-Week Roadmap

```
Week 1  →  Data layer (IDMapper + OSMParser, including the Graph class it builds on)
Week 2  →  Math layer (Haversine) + A* (build it yourself, then integrate)
Week 3  →  Output layer (GeoJSON) + routing app
Week 4  →  Tests + Leaflet visualizer + polish
```

---
---

# WEEK 1 — Data Layer
## IDMapper + Graph Class + OSMParser

---

### Step 1.1 — Install and Understand pugixml
**Time estimate: 2 hours**

pugixml is a fast, lightweight C++ XML parser. CMake's FetchContent
downloads it automatically — you don't install it manually.

#### Experiment First
Before writing parser code, write a standalone test:

```cpp
#include <pugixml.hpp>
#include <iostream>

int main() {
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file("data/sample.osm");

    if (!result) {
        std::cerr << "Parse error: " << result.description() << "\n";
        return 1;
    }

    // Iterate all <node> elements
    for (pugi::xml_node node : doc.child("osm").children("node")) {
        long long id  = node.attribute("id").as_llong();
        double   lat  = node.attribute("lat").as_double();
        double   lon  = node.attribute("lon").as_double();
        std::cout << "Node " << id << ": " << lat << ", " << lon << "\n";
    }

    // Iterate all <way> elements
    for (pugi::xml_node way : doc.child("osm").children("way")) {
        std::cout << "Way " << way.attribute("id").as_llong() << "\n";
        for (pugi::xml_node nd : way.children("nd")) {
            std::cout << "  refs node: " << nd.attribute("ref").as_llong() << "\n";
        }
    }
}
```

Questions to answer after running this:
1. What does `doc.child("osm")` return?
2. What is the difference between `children("node")` and `child("node")`?
3. What happens if an attribute doesn't exist — what does `as_llong()` return?

---

### Step 1.2 — IDMapper Implementation
**Time estimate: 3 hours**

#### Implement Before OSMParser (parser depends on it)

```cpp
// Core data members
std::unordered_map<long long, int> osm_to_dense_;  // osm_id → index
std::vector<long long>             dense_to_osm_;   // index → osm_id
int                                next_id_ = 0;
```

#### Implement getOrCreate Step by Step
```
1. Check if osm_id already in osm_to_dense_
2. If YES: return existing dense ID
3. If NO:
   a. Assign next_id_ as new dense ID
   b. Insert (osm_id → next_id_) into osm_to_dense_
   c. Push osm_id to dense_to_osm_ vector
   d. Increment next_id_
   e. Return the new dense ID
```

#### Manual Trace Exercise
Trace through these 5 calls and write the state of both maps after each:
```
getOrCreate(4294967296)  → expected: 0
getOrCreate(7823641092)  → expected: 1
getOrCreate(4294967296)  → expected: 0  (already exists)
getOrCreate(9000000001)  → expected: 2
getOrCreate(7823641092)  → expected: 1  (already exists)
```

After all calls:
- `osm_to_dense_` should have 3 entries
- `dense_to_osm_` should have 3 entries
- `next_id_` should be 3

#### Acceptance Criteria
- [ ] `getOrCreate` is idempotent for same ID
- [ ] `getOSM(getDense(id)) == id` for all registered IDs
- [ ] `size()` returns unique ID count (not call count)
- [ ] `getDense` throws for unregistered ID
- [ ] All 5 IDMapper unit tests pass

---

### Step 1.3 — Graph Class + OSMParser Implementation
**Time estimate: 8–10 hours (most complex step)**

#### Build the Graph Class First

Before any OSM-specific code, you need the small generic graph the parser
builds: `Graph<NodeType, WeightType>`. This is one header, no `.cpp` needed.

```
unordered_map<NodeType, vector<Edge>> as the adjacency list, where
  Edge { NodeType to; WeightType weight; }

Methods needed: addNode, addEdge(u, v, weight, bidirectional = true),
hasNode, hasEdge, neighbors, nodeCount, edgeCount, getAllNodes
```

The `bidirectional` flag on `addEdge` matters a lot for OSM data: a one-way
road must only create a single directed edge, while a normal two-way road
creates edges in both directions from a single `addEdge` call.

```
Graph<int,double> g;
g.addEdge(1, 2, 5.0);              // bidirectional by default
g.addEdge(2, 3, 3.0, false);       // one-way: 2 → 3 only

g.hasEdge(1, 2) → true
g.hasEdge(2, 1) → true   (bidirectional)
g.hasEdge(2, 3) → true
g.hasEdge(3, 2) → false  (one-way)
```

Graph acceptance criteria (verify before moving to the parser):
- [ ] `addEdge` with default args creates edges in both directions
- [ ] `addEdge(..., false)` creates only the forward edge
- [ ] `nodeCount()` and `edgeCount()` match manual counts
- [ ] All 4 Graph unit tests pass

#### Parse in Two Passes

**Why two passes?**

```
Problem: A <way> references node IDs.
         The <node> elements with coordinates may appear AFTER the <way>.
         You need coordinates to compute Haversine edge weights.
         But you encounter the way reference before seeing the node.

Solution: Two-pass parsing.
  Pass 1: Read ALL <node> elements → build osm_id → GeoNode map
  Pass 2: Read ALL <way> elements → use node map to build edges
```

```cpp
void OSMParser::parse(filepath, graph, nodes, mapper) {
    // Pass 1: Collect all nodes
    std::unordered_map<long long, GeoNode> node_map;
    for each <node> in XML:
        node_map[id] = GeoNode{id, lat, lon}

    // Pass 2: Build graph edges from ways
    for each <way> in XML:
        if not isHighway(way): continue      // skip rivers, buildings, etc.
        bool oneway = isOneway(way)

        collect sequence of nd refs into: vector<long long> ref_sequence

        for i in 0..ref_sequence.size()-2:
            long long osm_u = ref_sequence[i]
            long long osm_v = ref_sequence[i+1]

            if node_map doesn't have osm_u or osm_v: continue  // missing node

            int dense_u = mapper.getOrCreate(osm_u)
            int dense_v = mapper.getOrCreate(osm_v)

            // Ensure GeoNode vector is large enough
            if nodes.size() <= max(dense_u, dense_v):
                nodes.resize(max(dense_u, dense_v) + 1)
            nodes[dense_u] = node_map[osm_u]
            nodes[dense_v] = node_map[osm_v]

            // Compute edge weight using Haversine
            double weight = haversine::distance(node_map[osm_u], node_map[osm_v])

            // graph is the Graph<int,double> you just built above
            graph.addEdge(dense_u, dense_v, weight, !oneway)
}
```

Note that `addEdge`'s `bidirectional` parameter does the oneway/two-way
decision in a single call — pass `!oneway` directly.

#### Highway Tag Values to Accept
Not all highways are roads. Accept these:

```cpp
static const std::unordered_set<std::string> VALID_HIGHWAY_TYPES = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service",
    "motorway_link", "trunk_link", "primary_link",
    "secondary_link", "tertiary_link", "living_street", "road"
};
```

Reject: "footway", "cycleway", "path", "steps", "pedestrian"
(unless you want a pedestrian routing mode — optional extension)

#### Acceptance Criteria
- [ ] sample.osm parses without exception
- [ ] Node count matches expected value from manual count
- [ ] Edge count is correct (2x way segments for bidirectional ways)
- [ ] All edge weights are > 0
- [ ] Oneway ways create directed edges only
- [ ] Missing node references are skipped gracefully

---

### Week 1 Checkpoint

**Before moving to Week 2:**
- [ ] Graph<int,double>: all 4 unit tests pass
- [ ] IDMapper: all 5 unit tests pass
- [ ] OSMParser: parses sample.osm correctly
- [ ] Can explain the two-pass parsing strategy verbally
- [ ] Can explain the ID compression problem and solution in 60 seconds

---
---

# WEEK 2 — Math + Pathfinding Layer
## Haversine + A\* (Built In This Repo)

---

### Step 2.1 — Haversine Implementation
**Time estimate: 3 hours**

#### Understand the Formula First

The Haversine formula for distance between points $(\phi_1, \lambda_1)$ and $(\phi_2, \lambda_2)$:

$$a = \sin^2\!\left(\frac{\Delta\phi}{2}\right) + \cos\phi_1\cos\phi_2\sin^2\!\left(\frac{\Delta\lambda}{2}\right)$$

$$d = 2R \arcsin\!\left(\sqrt{a}\right)$$

Where:
- $\phi$ = latitude in radians
- $\lambda$ = longitude in radians
- $R$ = 6371.0 km (Earth's mean radius)

#### Implement Step by Step
```
1. Convert lat1, lon1, lat2, lon2 from degrees to radians
   (multiply by π/180)
2. Compute Δφ = φ2 - φ1
3. Compute Δλ = λ2 - λ1
4. Compute a = sin²(Δφ/2) + cos(φ1) × cos(φ2) × sin²(Δλ/2)
5. Compute c = 2 × arcsin(√a)
6. Return R × c
```

#### Verification Tests (do these manually first)

| From | To | Expected Distance |
|---|---|---|
| London (51.5074°N, 0.1278°W) | Paris (48.8566°N, 2.3522°E) | ~341 km |
| Mumbai (19.0760°N, 72.8777°E) | Delhi (28.6139°N, 77.2090°E) | ~1153 km |
| Same point | Same point | 0 km |

Compute these by hand (use a calculator) before writing code.
Then verify your implementation matches.

#### Common Bugs to Avoid
```cpp
// BUG 1: Forgetting to convert degrees to radians
double a = sin(lat1/2) * sin(lat1/2)...  // WRONG — lat1 is in degrees

// BUG 2: Wrong argument order to sin/cos
double a = sin(dlat) * sin(dlon)...  // WRONG — mixing lat and lon deltas

// BUG 3: GeoJSON lon/lat reversal in output (not here, but remember it)
```

#### Acceptance Criteria
- [ ] London-Paris distance within 5km of 341km
- [ ] Same point returns exactly 0.0
- [ ] Function is symmetric: dist(A,B) == dist(B,A)
- [ ] Always returns non-negative value
- [ ] All 5 Haversine unit tests pass

---

### Step 2.2 — Build A\* and Connect the Haversine Heuristic
**Time estimate: 4–5 hours**

Unlike the Graph class, which is pure bookkeeping, A\* is where the actual
"intelligence" of the routing engine lives. Build it as a standalone, generic
function in this repo: `astar(Graph<NodeType,WeightType>&, src, dst, heuristic)`.

#### The Algorithm
```
1. priority_queue keyed on f(n) = g(n) + h(n), min-heap via greater<>
2. Push (f=h(src), g=0, src) to start
3. Pop cheapest f(n). If already finalized with a cheaper g, skip (stale entry).
4. If popped node == dst: reconstruct path, stop.
5. Otherwise, for each neighbor: compute tentative g, push if improved.
6. Track nodesVisited = number of nodes popped and actually expanded.
7. If queue empties without reaching dst: return empty path.
```

#### Why It's Correct (Admissibility)
- An admissible heuristic never overestimates the true remaining cost
- Haversine distance is the shortest possible distance between two points
  on Earth's surface — any real road path is >= that distance
- Therefore Haversine is admissible here, which guarantees A\* still finds
  the optimal path (same guarantee Dijkstra has, but visiting fewer nodes)

#### The Lambda Bridge Pattern

```cpp
// In main_routing.cpp

// The nodes vector maps dense_id → GeoNode (with lat, lon)
std::vector<osm::GeoNode> nodes;

// Create heuristic lambda that captures nodes vector by reference
// This is what connects the generic astar() function to geography —
// astar() itself knows nothing about lat/lon, only about NodeType and a
// std::function<double(NodeType,NodeType)>
auto heuristic = [&nodes](int a, int b) -> double {
    return osm::haversine::distance(nodes[a], nodes[b]);
};

// Pass to this repo's own astar() — astar() has zero geography-specific code
auto result = astar(graph, src_dense, dst_dense, heuristic);
```

#### Why This Is Elegant
- `astar()` has no knowledge of geography or Haversine — it just takes any
  heuristic function matching the right signature
- All the geography lives in the lambda, not inside the algorithm
- This is the **Open-Closed Principle**: open for extension (new heuristics),
  closed for modification (the search algorithm itself never changes)

#### Verify A\* Works with Real Data
After implementing:
1. Parse sample.osm
2. Pick two connected nodes (check your sample.osm manually)
3. Run A\* with the Haversine heuristic
4. Print path of dense IDs
5. Convert dense IDs back to OSM IDs using mapper.getOSM()
6. Convert to lat/lon using the nodes vector
7. Verify path makes geographic sense

#### Acceptance Criteria
- [ ] `astar()` returns a non-empty path for connected nodes in sample.osm
- [ ] Path starts at source dense ID, ends at destination dense ID
- [ ] Every consecutive pair in path has an edge in the graph
- [ ] Heuristic values are always <= actual path distance (admissibility check)
- [ ] `nodesVisited` is tracked and reported correctly

---

### Week 2 Checkpoint

**Before moving to Week 3:**
- [ ] Haversine unit tests all pass
- [ ] A\* (your own implementation) finds a path on sample.osm with the
      Haversine heuristic
- [ ] Can explain lambda capture by reference vs by value
- [ ] Can derive the Haversine formula from memory (not code — math)
- [ ] Can explain why an admissible heuristic preserves optimality

---
---

# WEEK 3 — Output Layer
## GeoJSON Exporter + Routing App

---

### Step 3.1 — GeoJSON Exporter
**Time estimate: 4 hours**

#### Understand GeoJSON Structure First

Open https://geojson.io in your browser. Click on the map, draw a line.
Look at the JSON on the right side. That's what you're generating.

```json
{
  "type": "FeatureCollection",
  "features": [
    {
      "type": "Feature",
      "geometry": {
        "type": "LineString",
        "coordinates": [
          [87.3105, 22.3149],
          [87.3112, 22.3155],
          [87.3118, 22.3160]
        ]
      },
      "properties": {
        "total_distance_km": 0.847,
        "node_count": 3,
        "source_osm_id": 1001,
        "dest_osm_id": 1008
      }
    }
  ]
}
```

#### Implementation Approach

Use simple string building with `std::ostringstream`:

```cpp
std::string GeoJSONExporter::toGeoJSON(
    const std::vector<int>&     path,
    const std::vector<GeoNode>& nodes) {

    if (path.empty())
        throw std::invalid_argument("Cannot export empty path");

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(7);  // 7 decimal places for coordinates

    oss << "{\n";
    oss << "  \"type\": \"FeatureCollection\",\n";
    oss << "  \"features\": [{\n";
    oss << "    \"type\": \"Feature\",\n";
    oss << "    \"geometry\": {\n";
    oss << "      \"type\": \"LineString\",\n";
    oss << "      \"coordinates\": [\n";

    for (int i = 0; i < path.size(); i++) {
        const GeoNode& node = nodes[path[i]];
        // CRITICAL: GeoJSON order is [longitude, latitude]
        oss << "        [" << node.lon << ", " << node.lat << "]";
        if (i < path.size() - 1) oss << ",";
        oss << "\n";
    }

    oss << "      ]\n";
    oss << "    },\n";
    oss << "    \"properties\": {\n";
    oss << "      \"total_distance_km\": " << totalDistance(path, nodes) << ",\n";
    oss << "      \"node_count\": " << path.size() << "\n";
    oss << "    }\n";
    oss << "  }]\n";
    oss << "}\n";

    return oss.str();
}
```

#### Validation
After generating, paste output into https://geojson.io
You should see a line drawn on the map at your coordinates.
If map shows line in ocean → you have lat/lon reversed.

#### Acceptance Criteria
- [ ] Output is valid JSON (test with jsonlint.com)
- [ ] geojson.io shows line in correct geographic location
- [ ] Properties include total_distance_km and node_count
- [ ] Empty path throws std::invalid_argument
- [ ] `toFile()` writes correct file that can be uploaded to geojson.io

---

### Step 3.2 — main_routing.cpp
**Time estimate: 4–5 hours**

#### CLI Interface

```bash
# Usage
./osm_router <osm_file> <source_osm_id> <destination_osm_id>

# Example
./osm_router data/sample.osm 1001 1008

# Output
output/route.geojson   ← generated automatically
```

#### Pipeline Implementation Order

```
Step 1: Parse CLI arguments, validate count
Step 2: Create Graph<int, double>, nodes vector, IDMapper
Step 3: OSMParser::parse() → fills all three
Step 4: Convert source/dest OSM IDs to dense IDs via mapper
        Handle: source or dest not found in map → print error, exit
Step 5: Build Haversine lambda heuristic
Step 6: Timer::start()
Step 7: astar(graph, src_dense, dst_dense, heuristic)
Step 8: Timer::stop()
Step 9: Handle empty path → "No route found" message
Step 10: GeoJSONExporter::toFile(path, nodes, "output/route.geojson")
Step 11: Print stats table (see required output format in the prompt file)
```

#### Error Handling Required

```cpp
// Source OSM ID not in parsed graph
if (!mapper.contains(src_osm_id)) {
    std::cerr << "Error: Source node " << src_osm_id
              << " not found in OSM data.\n";
    std::cerr << "Tip: Only nodes that are part of highway ways are included.\n";
    return 1;
}

// No path found (disconnected graph)
if (path.empty()) {
    std::cerr << "No route found between the specified nodes.\n";
    std::cerr << "The nodes may be in disconnected road segments.\n";
    return 1;
}
```

#### Acceptance Criteria
- [ ] Runs successfully on sample.osm with valid node IDs
- [ ] Generates valid route.geojson
- [ ] Prints stats in formatted table
- [ ] Graceful error message for invalid node IDs
- [ ] Graceful error message for no path found
- [ ] Shows A\* nodes-visited count clearly in the output

---

### Week 3 Checkpoint

**Before moving to Week 4:**
- [ ] Full pipeline works end-to-end on sample.osm
- [ ] route.geojson displays correctly on geojson.io
- [ ] Can demonstrate full demo in under 2 minutes
- [ ] Stats output shows a meaningful nodes-visited count

---
---

# WEEK 4 — Tests + Visualizer + Polish

---

### Step 4.1 — Unit Tests
**Time estimate: 4 hours**

Run through every test in the prompt file (test_graph.cpp, test_idmapper.cpp,
test_haversine.cpp, test_parser.cpp, test_routing.cpp) and make sure all pass.

#### Common Failures and Fixes

| Failure | Likely Cause | Fix |
|---|---|---|
| Graph test: oneway edge is bidirectional | `addEdge` ignored the `bidirectional` flag | Check the conditional in `addEdge` |
| Parser test: wrong node count | Missing node in sample.osm | Verify sample.osm manually |
| Haversine: London-Paris off by 100km | Forgot degrees→radians conversion | Add `* DEG_TO_RAD` |
| IDMapper: round-trip fails | dense_to_osm_ not updated in getOrCreate | Push to vector in getOrCreate |
| Routing: path not valid | hasEdge() uses wrong direction | Check directed vs undirected |

---

### Step 4.2 — Leaflet.js Visualizer
**Time estimate: 3–4 hours**

#### Why Leaflet (Not a General-Purpose Graph Viz Library)
- A general-purpose force-directed layout is great for abstract graphs, but
  this data has real coordinates — it should render on an actual map
- Leaflet is map-specific — renders on real OSM tile layer, with streets,
  buildings, and geographic context for free
- Your route needs to appear in its real-world location, not as an abstract
  node-link diagram

#### Key Leaflet Concepts

```javascript
// Initialize map
const map = L.map('map').setView([22.3149, 87.3105], 15);

// Add tile layer (real OpenStreetMap tiles — free, no API key)
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    attribution: '© OpenStreetMap contributors'
}).addTo(map);

// Load GeoJSON and draw route
fetch('output/route.geojson')
    .then(r => r.json())
    .then(data => {
        const layer = L.geoJSON(data, {
            style: { color: '#ff0000', weight: 4, opacity: 0.8 }
        }).addTo(map);

        // Fit map to route bounds automatically
        map.fitBounds(layer.getBounds());

        // Show distance in popup
        const props = data.features[0].properties;
        layer.bindPopup(
            `Distance: ${props.total_distance_km.toFixed(2)} km<br>
             Waypoints: ${props.node_count}`
        );
    });
```

#### File Upload Feature
Instead of hardcoding the GeoJSON path, allow drag-and-drop:

```javascript
document.getElementById('geojson-upload').addEventListener('change', (e) => {
    const file = e.target.files[0];
    const reader = new FileReader();
    reader.onload = (event) => {
        const geojson = JSON.parse(event.target.result);
        displayRoute(geojson);
    };
    reader.readAsText(file);
});
```

#### Acceptance Criteria
- [ ] map.html opens in browser without errors
- [ ] Uploading route.geojson draws red line on real map
- [ ] Map auto-zooms to route bounds
- [ ] Popup shows distance and waypoint count
- [ ] Works on Chrome and Firefox

---

### Step 4.3 — Real KGP Data Demo
**Time estimate: 3 hours**

#### Download Real Data

```python
# Install: pip install osmnx
import osmnx as ox

# Download KGP campus road network
G = ox.graph_from_place("IIT Kharagpur, India", network_type="drive")
ox.save_graphml(G, "data/kharagpur.osm")
print(f"Nodes: {len(G.nodes)}, Edges: {len(G.edges)}")
```

#### Find Valid Node IDs

```python
# Print first 10 node IDs to use as source/destination
for node_id in list(G.nodes)[:10]:
    data = G.nodes[node_id]
    print(f"ID: {node_id}, lat: {data['y']:.4f}, lon: {data['x']:.4f}")
```

#### Run Real Demo

```bash
./build/apps/osm_router data/kharagpur.osm <node_id_1> <node_id_2>
```

#### What to Screenshot for CV/Portfolio
1. Terminal output showing parse stats + A\* nodes-visited count
2. map.html with route drawn on KGP campus
3. geojson.io with same route (shows it works independently)

---

### Step 4.4 — Interview Prep
**Time estimate: 2 hours**

Prepare clear 90-second answers for each:

#### "Walk me through your OSM routing project"

```
Structure your answer as:
1. Problem: "I wanted to build something that routes on real maps like Google Maps"
2. Data: "Raw OpenStreetMap XML — messy, sparse 64-bit IDs, missing tags"
3. Key challenge: "OSM node IDs can't be used as array indices — memory explosion"
4. Solution: "Hash map to compress to dense 0-indexed IDs"
5. Algorithm: "Built a generic graph + A* with a Haversine heuristic for
   geographic accuracy"
6. Result: "Full pipeline — OSM XML in, GeoJSON path out, rendered on a real
   Leaflet map"
```

#### "Why A\* over a plain shortest-path search for routing?"

```
"Both find optimal shortest paths if implemented correctly. A* is faster
because it uses a heuristic — the Haversine distance to the destination —
to focus the search toward the goal instead of expanding outward in every
direction. On KGP campus, A* visited roughly 12x fewer nodes than an
unguided search while finding the same path. The key is that Haversine is
admissible — it never overestimates — so A*'s optimality guarantee holds."
```

#### "What was the hardest engineering challenge?"

```
"The ID compression problem. OSM assigns 64-bit node IDs globally across the
planet — nodes in India might have IDs like 9 billion. You can't use those as
array indices — that's 72 GB just for one array. I built a hash map that assigns
sequential dense IDs on first encounter, then use those for the adjacency list.
It's a classic memory-vs-compute trade-off — small extra memory for the map,
cache-friendly data structure as output."
```

#### "What is Haversine and why use it?"

```
"It computes the great-circle distance between two lat/lon points — the shortest
path along Earth's surface. For short distances, Euclidean (Pythagorean) distance
approximates it well, but as distance increases, Earth's curvature introduces
error. More importantly, 1 degree of longitude represents different physical
distances depending on latitude — it's ~111km at the equator but ~56km at 60°N.
Haversine handles this correctly. It also serves as the A* heuristic because it
always underestimates road distance — roads curve, Haversine goes straight."
```

---

## CV Entry

```
OSM Routing Engine  |  C++17, CMake, pugixml, Leaflet.js
──────────────────────────────────────────────────────────────────────────────
• Built a C++17 routing pipeline that parses raw OpenStreetMap XML (pugixml)
  and compresses sparse 64-bit OSM node IDs to dense indices via hash mapping
• Implemented a generic templated graph engine and A* search from scratch,
  using the Haversine formula as an admissible geographic heuristic
• A* visited ~12x fewer nodes vs an unguided search on the IIT Kharagpur
  campus road network
• Serialized paths to GeoJSON, visualized on Leaflet.js with real OSM tiles
• 25+ unit tests; zero-setup build via CMake FetchContent
```

---

## Common Mistakes Reference

| Mistake | Consequence | Detection | Fix |
|---|---|---|---|
| lat/lon reversed in GeoJSON | Route appears in ocean | geojson.io shows wrong location | Use [lon, lat] not [lat, lon] |
| Using OSM IDs as array indices | Segfault or OOM | Crash on large .osm files | Always go through IDMapper |
| Single-pass parsing | Missing nodes in ways | Some edges not created | Two-pass: nodes first, ways second |
| Non-highway ways included | Rivers become roads | Routes go through buildings | Check highway tag before adding edges |
| Degrees not converted to radians | Wrong Haversine output | London-Paris ~6km instead of 341km | Multiply by M_PI/180.0 |
| Forgetting oneway check | Bidirectional one-way roads | Routes violate traffic rules | Check oneway tag, pass bidirectional=false |
| Not handling disconnected nodes | Crash in path reconstruction | No path found exception | Check path.empty() before using it |

---

## Final Checklist — Project Complete

### Code
- [ ] `Graph.hpp`, `AStar.hpp`, and `Timer.hpp` are implemented in this repo
- [ ] All headers compile cleanly with `-Wall -Wextra`
- [ ] `osm::` namespace used consistently for OSM-specific code
- [ ] Every WHY comment present
- [ ] No code copied or referenced from any other project

### Tests
- [ ] 25+ tests all pass (graph, IDMapper, Haversine, parser, routing)
- [ ] Haversine London-Paris within 5km
- [ ] IDMapper round-trip verified
- [ ] Routing path validity verified

### Demo
- [ ] `./osm_router data/sample.osm <id1> <id2>` produces route.geojson
- [ ] route.geojson displays correctly on geojson.io
- [ ] map.html shows route on real Leaflet map
- [ ] Real KGP campus data loaded and routed successfully

### Interview Ready
- [ ] Can explain ID compression problem in 60 seconds
- [ ] Can explain Haversine admissibility in 90 seconds
- [ ] Can demo the full pipeline in under 2 minutes
- [ ] GitHub README has screenshots of working demo
