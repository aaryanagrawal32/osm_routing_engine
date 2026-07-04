# 01 — include/osm/OSMParser.hpp

**Source file:** [include/osm/OSMParser.hpp](../../include/osm/OSMParser.hpp)
**Role:** The public interface (contract) for the XML parser. Declares which functions exist, their parameters, and their preconditions/postconditions, without exposing the implementation.

---

## Part 0 — Prerequisites

### Header vs Implementation Split

C++ separates *declaration* (`.hpp`) from *definition* (`.cpp`):
- **Header (`.hpp`):** Tells the compiler "these functions exist, here are their signatures". Any `.cpp` that `#include`s this can call these functions.
- **Implementation (`.cpp`):** Contains the actual code that runs. Compiled once into an object file (`.obj`).

This separation allows multiple `.cpp` files to include the same header without duplicating code.

### `static` Class Methods

A `static` method belongs to the *class*, not to any specific instance. You call it as `OSMParser::parse(...)` without creating an `OSMParser` object. This is appropriate here because the parser has no per-instance state — it's a collection of stateless utility functions.

### `pugixml`

`pugixml` is a C++ XML parsing library. It provides:
- `pugi::xml_document` — represents a parsed XML file in memory (a DOM tree)
- `pugi::xml_node` — represents one XML element (e.g., `<way>`, `<tag>`)
- `pugi::xml_parse_result` — indicates whether the file was loaded successfully

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include <string>
#include <vector>
#include "Graph.hpp"
#include "IDMapper.hpp"
#include "Haversine.hpp"
#include <pugixml.hpp>
```
Six includes set up everything the parser needs:
- `<string>` and `<vector>` — standard containers for the filepath and nodes list
- `"Graph.hpp"` — the graph the parser fills in
- `"IDMapper.hpp"` — for ID compression
- `"Haversine.hpp"` — for the `GeoNode` struct and `haversine::distance` function
- `<pugixml.hpp>` — third-party XML parser (fetched by CMake's FetchContent)

```cpp
namespace osm {
class OSMParser {
public:
```
All parser code is inside the `osm::` namespace. The `public:` section declares the interface visible to callers.

```cpp
    static void parse(
        const std::string&        filepath,
        Graph<int, double>&       graph,
        std::vector<GeoNode>&     nodes,
        IDMapper&                 mapper
    );
```
**User-defined static method declaration.** This is the only public function callers need. Four parameters:
- `filepath` — `const std::string&` path to the `.osm` file (const = read-only, `&` = no copy)
- `graph` — output parameter, passed by non-const reference so `parse` can fill it in
- `nodes` — output `vector<GeoNode>` where index = dense ID gives the geo-coordinates
- `mapper` — output `IDMapper` for OSM ID ↔ dense ID lookups after parsing

The `static` keyword means: call it as `OSMParser::parse(...)`, not `obj.parse(...)`.

```cpp
private:
    static bool isHighway(const pugi::xml_node& way);
    static bool isOneway(const pugi::xml_node& way);
```
**User-defined private static helper declarations.** These are implementation details that callers don't need to know about. `pugi::xml_node` is a **built-in pugixml type** representing one XML element. Passing by `const&` avoids copying the node.

---

## Key Takeaways

| Concept | Detail |
|---|---|
| Header = contract | Declares what exists; `.cpp` defines how it works |
| `static void parse` | No object needed to call — use `OSMParser::parse(...)` |
| Output parameters | `graph`, `nodes`, `mapper` are filled by the function, not returned |
| `private` helpers | `isHighway` and `isOneway` are encapsulated — callers can't misuse them |
| `pugi::xml_node` | pugixml's node type representing one XML element |
