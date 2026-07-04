# Interview Preparation — Systems Design & Engineering Questions

This document covers the systems-level and software engineering questions likely to come up when discussing this project in a SWE or quant internship interview.

---

## Memory Optimization

**Q1: What was the core memory challenge with OSM data, and how did you solve it?**
> OSM node IDs are 64-bit integers assigned globally — values can be in the billions. Using them directly as array indices would require allocating an array of size `max_osm_id`, which for real-world data would be tens of gigabytes. We solved this with `IDMapper`: a bidirectional hash table that assigns each newly seen OSM ID a compact sequential integer (0, 1, 2, ...). A city with 500,000 nodes then only needs an array of size 500,000 — O(N) instead of O(max_osm_id).

**Q2: Why store `dense_to_osm_` as a `std::vector` and `osm_to_dense_` as an `std::unordered_map`?**
> These two data structures serve opposite lookup directions:
> - `osm_to_dense_` (hash map): frequent during parsing — given a raw OSM ID, quickly find its dense ID. O(1) average.
> - `dense_to_osm_` (vector): used for reverse lookups and output. Dense IDs are 0, 1, 2... so they can be used directly as vector indices for O(1) random access. A map would add unnecessary overhead.

---

## XML Parsing

**Q3: Instead of creating dense IDs, why couldn't we just skip `IDMapper` entirely and use the 64-bit OSM IDs with `std::unordered_map` everywhere?**
> We absolutely could have—it would produce the exact same routes. However, we used dense IDs for two critical performance reasons:
> 1. **CPU Cache Locality:** A* calls the heuristic function millions of times. Looking up coordinates via a dense array index (`nodes[dense_id]`) is an instant O(1) contiguous memory access, resulting in high CPU cache hits. Hash map lookups (`nodes[osm_id]`) require hashing, jumping to random memory buckets, and resolving collisions, causing slow cache misses.
> 2. **Memory Overhead:** A hash map has massive overhead (storing keys, bucket pointers, and maintaining 30% empty space to reduce collisions). A `std::vector` of coordinates is tightly packed. Compressing sparse global IDs into dense `0...N-1` indices is the industry standard trick to unlock flat-array performance in graph theory.

**Q4: Why did you use `pugixml` and not standard `<fstream>` to read the OSM file?**
> `.osm` files are XML — hierarchically structured data with nested elements and attributes. Reading with `std::ifstream` would require writing a custom XML parser from scratch. `pugixml` provides a complete DOM parser that handles nested tags, attribute extraction, and encoding correctly. It builds the entire document in memory (DOM model) enabling O(1) random access to any element by traversal.

**Q5: What is the difference between a DOM and a SAX XML parser? Which is `pugixml`?**
> - **DOM (Document Object Model):** Loads the entire XML into memory as a tree. Allows random access and two-pass parsing. Higher memory usage.
> - **SAX (Simple API for XML):** Streams through the file event-by-event ("tag opened", "tag closed"). Lower memory, but you can only do one-pass parsing.
> 
> `pugixml` is a **DOM parser**. We specifically needed DOM for the two-pass strategy: Pass 1 collects all `<node>` coordinates into a `node_map`; Pass 2 processes `<way>` elements and looks up node coordinates by ID. With SAX, a `<way>` might reference nodes that haven't been read yet.

**Q6: Why two passes in `OSMParser::parse`?**
> The OSM format does not guarantee that `<node>` elements appear before the `<way>` elements that reference them. In practice they usually do, but it's not guaranteed. The two-pass approach handles any ordering: Pass 1 always reads all nodes first; Pass 2 can safely look up any node ID in `node_map`.

---

## C++ Design Patterns

**Q7: Why are `Graph` and `astar` template-based while `OSMParser` and `GeoJSONExporter` are not?**
> `Graph<NodeType, WeightType>` and `astar` are *generic algorithms* — they don't inherently care about OSM IDs or geographic coordinates. Making them templates allows reuse for any graph problem (e.g., a scheduler using string node labels). Template definitions must be in headers because the compiler generates the concrete class at the call site.
> 
> `OSMParser` and `GeoJSONExporter` are domain-specific — they always deal with OSM XML and geographic data. There's no benefit to making them generic, and keeping them non-template allows the implementation to live in a separate `.cpp` file.

**Q8: Why are `OSMParser::parse`, `GeoJSONExporter::toGeoJSON`, etc. `static` methods?**
> These operations have no per-instance state. There's no reason to create an `OSMParser` object just to call `parse()`. `static` makes the call site cleaner (`OSMParser::parse(...)`) and prevents misuse (no accidental state sharing between two parse operations).

**Q9: Explain the lambda bridge pattern used in `main_routing.cpp`.**
> `astar` accepts a `std::function<double(int, int)>` heuristic — a function that takes two node IDs and returns an estimated cost. But `haversine::distance` takes two `GeoNode` structs. A lambda bridges this mismatch by *capturing* the `nodes` vector:
> ```cpp
> auto heuristic = [&nodes](int a, int b) {
>     return haversine::distance(nodes[a], nodes[b]);
> };
> ```
> The lambda captures `nodes` by reference. When A* calls `heuristic(u, v)`, the lambda looks up `nodes[u]` and `nodes[v]` and calls Haversine. This decouples the algorithm from the domain-specific data without modifying either.

---

## The C++ Compilation Model

**Q10: Why are `.hpp` and `.cpp` files separated in C++?**
> They are separated to speed up compilation and hide implementation details. The `.hpp` (Header) acts as a blueprint (declaration) that tells other files what functions exist. The `.cpp` (Implementation) contains the actual code. If all code was in the header, every file that included it would copy-paste the full implementation, ballooning compile times and exposing private internals. 

**Q11: What is the One Definition Rule (ODR) and how does it relate to headers?**
> The ODR states that a function or variable can be declared many times, but its implementation (body) must be defined exactly once in the entire compiled program. If you define a normal function in a `.hpp` file and include it in two different `.cpp` files, the linker will see two identical implementations and crash with a "Multiple Definition" error. By putting declarations in the `.hpp` and the definition in exactly one `.cpp` file, we satisfy the ODR.

**Q12: If putting code in `.hpp` violates the ODR, how do `Graph.hpp`, `AStar.hpp`, and `Timer.hpp` work without `.cpp` files?**
> C++ has specific exceptions to the ODR:
> 1. **Templates (`Graph.hpp`):** Templates are not real code; they are recipes. The compiler generates the code at the call site. Therefore, templates *must* be fully defined in headers.
> 2. **`inline` keyword (`AStar.hpp`, `Haversine.hpp`):** Marking a function `inline` tells the linker to forgive the ODR violation and silently merge duplicate definitions.
> 3. **In-class definitions (`Timer.hpp`, `IDMapper.hpp`):** Methods defined entirely inside the `class { ... }` block in a header are automatically marked `inline` by the compiler.

**Q13: What does the `static` keyword do, and why is it used in this project?**
> `static` has two completely different meanings depending on context:
> 1. **Inside a class (`OSMParser::parse`):** It means the method belongs to the class itself, not to an instance object. You can call it without creating an `OSMParser` object. This was an optional, but cleaner, design choice.
> 2. **At file scope (`VALID_HIGHWAY_TYPES` in `OSMParser.cpp`):** It gives the variable *internal linkage*, hiding it from all other `.cpp` files. This prevents the linker from throwing a multiple-definition error if another file uses the same name. This use is a necessity for safe global variables.

---

## Build System

**Q14: What is `FetchContent` in CMake and why is it useful?**
> `FetchContent` is a CMake module that downloads, builds, and makes available third-party libraries during the CMake configure step — without requiring developers to install them manually. For this project, both `pugixml` and `googletest` are fetched automatically. This means a fresh clone + `cmake -B build` + `cmake --build build` is completely self-contained.

**Q15: What does `PRIVATE` mean in `target_include_directories`?**
> `PRIVATE` means the include path applies only to this target's own compilation and is not forwarded to any targets that link to it. The three options are:
> - `PRIVATE` — only for this target
> - `PUBLIC` — for this target AND any consumer that links to it
> - `INTERFACE` — only for consumers, not for this target itself
> 
> Since executables like `osm_router` are never linked-to by other targets, `PRIVATE` is always correct here.

---

## Error Handling and Correctness

**Q16: What happens if the user provides an OSM node ID that's not a highway node?**
> `mapper.contains(source_id)` will return `false` — because only nodes that appear in highway ways are added to the `IDMapper` during parsing. `main_routing.cpp` checks this and prints a descriptive error: "Tip: Ensure the node is part of a routable highway way." This prevents a crash and guides the user.

**Q17: How do you handle disconnected graph components?**
> A* returns an `AStarResult` with an empty `path` vector when the destination is unreachable. The main application checks `astar_res.path.empty()` and prints: "The nodes may be in disconnected segments of the road network." No crash occurs — the empty-path design is part of the A* contract.
