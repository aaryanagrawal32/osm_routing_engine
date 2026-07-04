# 02 — XML Format & pugixml Library

> **Context for this project:** OSM data is stored in `.osm` files, which are XML files. Your project uses **pugixml** — a fast, lightweight C++ XML parser — to read and traverse these files inside `OSMParser.cpp`. This document explains XML from scratch, then covers every pugixml function your code uses.

---

## Table of Contents

1. [What is XML?](#1-what-is-xml)
2. [XML Syntax — Complete Rules](#2-xml-syntax--complete-rules)
   - 2.1 [Elements (Tags)](#21-elements-tags)
   - 2.2 [Attributes](#22-attributes)
   - 2.3 [Nesting and the Tree Structure](#23-nesting-and-the-tree-structure)
   - 2.4 [Self-Closing Tags](#24-self-closing-tags)
   - 2.5 [Comments](#25-comments)
   - 2.6 [The XML Declaration](#26-the-xml-declaration)
3. [Why OSM Uses XML](#3-why-osm-uses-xml)
4. [The DOM Model — How pugixml Sees Your File](#4-the-dom-model--how-pugixml-sees-your-file)
5. [pugixml Library — What It Is](#5-pugixml-library--what-it-is)
6. [pugixml Core API — Every Function Used in Your Project](#6-pugixml-core-api--every-function-used-in-your-project)
   - 6.1 [`xml_document` and `load_file()`](#61-xml_document-and-load_file)
   - 6.2 [`xml_parse_result`](#62-xml_parse_result)
   - 6.3 [`xml_node`](#63-xml_node)
   - 6.4 [`child()`](#64-child)
   - 6.5 [`next_sibling()`](#65-next_sibling)
   - 6.6 [`attribute()` and `.value()`](#66-attribute-and-value)
   - 6.7 [`.as_llong()`, `.as_double()`](#67-as_llong-as_double)
7. [Your `OSMParser.cpp` — Complete Line-by-Line Walkthrough](#7-your-osmparservcpp--complete-line-by-line-walkthrough)
8. [Two-Pass Parsing — Why It Is Necessary](#8-two-pass-parsing--why-it-is-necessary)
9. [How pugixml Gets Into Your Project (CMake FetchContent)](#9-how-pugixml-gets-into-your-project-cmake-fetchcontent)
10. [pugixml vs Alternatives](#10-pugixml-vs-alternatives)
11. [Common XML Errors and What They Look Like](#11-common-xml-errors-and-what-they-look-like)
12. [Quick Reference Cheat Sheet](#12-quick-reference-cheat-sheet)

---

## 1. What is XML?

**XML** stands for **eXtensible Markup Language**. It is a text-based format designed to store and transport structured data in a way that is:
- **Human-readable** — you can open it in any text editor and understand it
- **Machine-readable** — parsers can reliably extract structured information
- **Self-describing** — the element names tell you what the data means

XML was defined by the W3C in 1998 and is used everywhere: configuration files, data exchange between systems, office document formats (`.docx`, `.xlsx`), SVG images, and — of course — OSM map data.

**Simple analogy:** XML is like an outline or a set of nested labeled boxes:

```
Box: "osm"
  ├── Box: "node" (label: id=1001, lat=22.31, lon=87.31)
  ├── Box: "node" (label: id=1002, lat=22.32, lon=87.32)
  └── Box: "way"  (label: id=2001)
       ├── Box: "nd"  (label: ref=1001)
       ├── Box: "nd"  (label: ref=1002)
       └── Box: "tag" (label: k=highway, v=residential)
```

In XML syntax, those "labeled boxes" are called **elements**, and the "labels" are called **attributes**.

---

## 2. XML Syntax — Complete Rules

### 2.1 Elements (Tags)

An **element** consists of an **opening tag**, content, and a **closing tag**:

```xml
<way id="2001">
    ...content here...
</way>
```

- Opening tag: `<way id="2001">`
- Closing tag: `</way>`
- The element name is `way`
- Everything between the tags is the element's **content** (which can include child elements)

**Rules for element names:**
- Must start with a letter or underscore
- Can contain letters, digits, hyphens, underscores, periods
- **Case-sensitive** — `<Node>` and `<node>` are DIFFERENT elements
- Cannot contain spaces

---

### 2.2 Attributes

Attributes are **key-value pairs** placed inside the opening tag:

```xml
<node id="1001" lat="22.3149" lon="87.3105"/>
```

Here:
- `id` is an attribute with value `"1001"`
- `lat` is an attribute with value `"22.3149"`
- `lon` is an attribute with value `"87.3105"`

**Rules for attributes:**
- Values MUST be enclosed in quotes (`"value"` or `'value'`)
- An element cannot have two attributes with the same name
- Order of attributes does not matter (parsers treat them as a set)

---

### 2.3 Nesting and the Tree Structure

XML elements can be nested inside each other, creating a **tree** (hierarchy):

```xml
<osm version="0.6">
    <way id="2001">
        <nd ref="1001"/>
        <nd ref="1002"/>
        <tag k="highway" v="residential"/>
    </way>
</osm>
```

**Tree terminology:**
- `<osm>` is the **root** element (the top of the tree)
- `<way>` is a **child** of `<osm>`
- `<nd>` and `<tag>` are **children** of `<way>` and **siblings** of each other
- `<osm>` is the **parent** of `<way>`

**Critical rule:** Tags must be properly nested. You cannot do:
```xml
<way><nd></way></nd>   <!-- WRONG: overlapping tags -->
```

---

### 2.4 Self-Closing Tags

If an element has **no content** (no child elements, no text), it can be written as a self-closing tag:

```xml
<node id="1001" lat="22.3149" lon="87.3105"/>
```

This is exactly equivalent to:
```xml
<node id="1001" lat="22.3149" lon="87.3105"></node>
```

OSM `<node>` and `<nd>` and `<tag>` elements are always self-closing because their data is entirely in attributes.

---

### 2.5 Comments

Comments in XML use the `<!-- ... -->` syntax:

```xml
<!-- Nodes: geographic points -->
<node id="1001" lat="22.3149" lon="87.3105"/>

<!-- Disconnected node -->
<node id="9999" lat="22.3200" lon="87.3200"/>
```

Comments are ignored by the XML parser (including pugixml). They are purely for human readers.

---

### 2.6 The XML Declaration

The first line of an XML file is usually a **declaration**:

```xml
<?xml version="1.0" encoding="UTF-8"?>
```

- `version="1.0"` — the XML standard version (1.0 is by far the most common)
- `encoding="UTF-8"` — the character encoding. UTF-8 can represent every character in every human language.

This line is technically optional but strongly recommended. `pugixml` handles it automatically.

---

## 3. Why OSM Uses XML

OSM chose XML for the `.osm` format for several reasons:

| Reason | Explanation |
|--------|-------------|
| **Human-readable** | You can inspect a `.osm` file in any text editor |
| **Universal tooling** | XML parsers exist for every language |
| **Flexible tags** | The `<tag k="..." v="..."/>` system lets OSM add any metadata without schema changes |
| **Self-describing** | The file structure documents itself |
| **Established standard** | 1998 W3C standard — stable, well-documented |

> **Note on performance:** For very large datasets (entire countries), OSM also uses a binary format called **PBF (Protobuf Binary Format)** which is ~5-8x smaller and much faster to parse. Your current project uses XML (`.osm`), which is fine for cities and neighborhoods.

---

## 4. The DOM Model — How pugixml Sees Your File

When pugixml loads an XML file, it does not process it line-by-line. Instead it builds a **DOM** (Document Object Model) — an **in-memory tree** representing the entire document.

```
xml_document  (the entire file)
└── xml_node: "osm"  (root element)
     ├── xml_node: "node"  {id=1001, lat=22.3149, lon=87.3105}
     ├── xml_node: "node"  {id=1002, lat=22.3155, lon=87.3112}
     ├── xml_node: "node"  {id=1003, ...}
     │     ...
     ├── xml_node: "way"   {id=2001}
     │    ├── xml_node: "nd"   {ref=1001}
     │    ├── xml_node: "nd"   {ref=1002}
     │    ├── xml_node: "nd"   {ref=1003}
     │    ├── xml_node: "tag"  {k=highway, v=residential}
     │    └── xml_node: "tag"  {k=name, v="Main Avenue"}
     ├── xml_node: "way"   {id=2002}
     │    └── ...
     └── xml_node: "way"   {id=2003}
          └── ...
```

Once the DOM is built:
- You can **navigate** it (go to children, siblings, parents)
- You can **query** it (find nodes by name, read attribute values)
- You do NOT need to re-read the file — everything is in memory

---

## 5. pugixml Library — What It Is

**pugixml** is a lightweight, fast XML parsing library for C++, created by Arseny Kapoulkine.

**Key properties:**
- **Header-friendly:** Can be used as a single `.hpp` + `.cpp` pair — no complex installation
- **Fast:** Uses a custom memory allocator and compact DOM representation
- **Standards-compliant:** Handles all well-formed XML (including UTF-8 and special characters)
- **No external dependencies:** Pure C++, no boost, no libxml2

**How your project gets pugixml:** Via CMake's `FetchContent` system — it downloads and compiles pugixml automatically at build time:

```cmake
# CMakeLists.txt
FetchContent_Declare(
    pugixml
    GIT_REPOSITORY https://github.com/zeux/pugixml.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(pugixml)
```

You include it in your code as:
```cpp
#include <pugixml.hpp>
```

---

## 6. pugixml Core API — Every Function Used in Your Project

### 6.1 `xml_document` and `load_file()`

```cpp
pugi::xml_document doc;
pugi::xml_parse_result result = doc.load_file(filepath.c_str());
```

**`pugi::xml_document`:**
The top-level object representing the entire XML file. Think of it as the "container" for the DOM tree. It inherits from `xml_node`, so you can call traversal functions directly on it.

**`load_file(const char* path)`:**
- Reads the file from disk
- Parses it into an in-memory DOM tree
- Returns an `xml_parse_result` object indicating success or failure
- Uses `filepath.c_str()` to convert `std::string` → `const char*` (C-style string), because pugixml was written before `std::string_view` was common

**Memory:** The entire file is loaded into RAM. For a typical city OSM file (50-200 MB), this is fine on modern hardware.

---

### 6.2 `xml_parse_result`

```cpp
pugi::xml_parse_result result = doc.load_file(filepath.c_str());

if (!result) {
    throw std::runtime_error(
        "Failed to parse OSM file: " + std::string(result.description())
    );
}
```

`xml_parse_result` is a struct that:
- **Converts to `bool`:** `true` = success, `false` = failure
- **`.description()`:** Returns a human-readable error message like `"Error reading file"` or `"Tag mismatch"` or `"End of file reached"` — very helpful for debugging

**Common failure reasons:**
- File does not exist → `"Error reading file"`
- Malformed XML (unclosed tag, bad attribute) → `"Tag mismatch"` or `"Attribute quote not closed"`
- File is empty → `"Document is empty"`

---

### 6.3 `xml_node`

`pugi::xml_node` is the fundamental type in pugixml. It represents **any node in the DOM tree** — whether it's an element, a comment, or the document root.

Key things to know:
- An `xml_node` can be **null** (represents "no node found") — like a `nullptr` but for XML nodes
- A null `xml_node` converts to `false` in a boolean context
- Most traversal functions return `xml_node` — you check if the result is null to know if the element exists

```cpp
pugi::xml_node osm_root = doc.child("osm");
if (!osm_root) {
    // child("osm") returned null → no <osm> element found
    throw std::runtime_error("Invalid OSM file: missing <osm> root element");
}
```

---

### 6.4 `child()`

```cpp
pugi::xml_node osm_root  = doc.child("osm");
pugi::xml_node first_node = osm_root.child("node");
pugi::xml_node first_way  = osm_root.child("way");
pugi::xml_node first_nd   = way.child("nd");
pugi::xml_node first_tag  = way.child("tag");
```

**`child(const char* name)`:**
- Returns the **first** child element with the given name
- Returns a null `xml_node` if no child with that name exists
- Searches only **direct children**, not grandchildren

**In your parser:**
- `doc.child("osm")` → finds the `<osm>` root element
- `osm_root.child("node")` → finds the FIRST `<node>` element (then you iterate with `next_sibling`)
- `way.child("nd")` → finds the first `<nd ref="..."/>` in a way
- `way.child("tag")` → finds the first `<tag k="..." v="..."/>` in a way

---

### 6.5 `next_sibling()`

```cpp
// Iterate over all <node> elements:
for (pugi::xml_node node = osm_root.child("node");
     node;                                            // loop while node is non-null
     node = node.next_sibling("node")) {              // advance to next <node>
    // process node...
}
```

**`next_sibling(const char* name)`:**
- Returns the **next sibling** with the given name
- A "sibling" is an element at the same level in the tree (same parent)
- Returns null after the last sibling → loop terminates

**Visualization:**
```
<osm>                     ← parent
  <node id="1001"/>       ← first sibling (child("node"))
  <node id="1002"/>       ← next_sibling("node")
  <node id="1003"/>       ← next_sibling("node")
  ...
  <way id="2001">         ← next_sibling("way") — different tag name, skipped by "node"
```

The loop condition `node` (without the name argument) would also return the `<way>` elements. By specifying `next_sibling("node")`, you **filter** and only get `<node>` siblings.

**This pattern is used three times in your parser:**
1. Iterating `<node>` elements in Pass 1
2. Iterating `<way>` elements in Pass 2
3. Iterating `<nd>` elements inside each way
4. Iterating `<tag>` elements inside each way (in `isHighway` and `isOneway`)

---

### 6.6 `attribute()` and `.value()`

```cpp
pugi::xml_attribute attr = node.attribute("id");
const char* raw_value    = attr.value();             // "1001"
std::string str_value    = std::string(attr.value()); // "1001" as std::string
```

**`attribute(const char* name)`:**
- Finds an attribute by name on an element
- Returns a null `xml_attribute` if the attribute does not exist
- A null attribute's `.value()` returns an empty string `""` (safe — no crash)

**`.value()`:**
- Returns the attribute's value as a raw `const char*` string
- Always UTF-8 encoded
- Safe to call on null attributes (returns `""`)

**In your parser:**
```cpp
// Reading the "k" and "v" attributes of a <tag> element:
std::string key   = tag.attribute("k").value();  // e.g. "highway"
std::string value = tag.attribute("v").value();  // e.g. "residential"
```

---

### 6.7 `.as_llong()`, `.as_double()`

```cpp
long long id  = node.attribute("id").as_llong();
double    lat = node.attribute("lat").as_double();
double    lon = node.attribute("lon").as_double();
```

pugixml attributes have **typed accessor methods** that parse the string value into a C++ numeric type:

| Method | Return Type | Use For |
|--------|-------------|---------|
| `.value()` | `const char*` | String attributes (`name`, `k`, `v`, ...) |
| `.as_string()` | `const char*` | Same as `.value()` |
| `.as_int()` | `int` | 32-bit integer attributes |
| `.as_llong()` | `long long` | 64-bit integer attributes — **OSM IDs** |
| `.as_double()` | `double` | Floating-point — **lat, lon coordinates** |
| `.as_bool()` | `bool` | Boolean attributes |
| `.as_float()` | `float` | Single-precision float (avoid — use double for coords) |

**Why `.as_llong()` for IDs?**
OSM node IDs can be up to ~9.8 × 10¹⁸ which exceeds `int` (max ~2.1 × 10⁹). `long long` holds up to ~9.2 × 10¹⁸.

**Why `.as_double()` for coordinates?**
Latitude/longitude values like `22.314900` need decimal precision. `double` gives ~15-16 significant digits, more than enough for GPS coordinates (which need ~7).

---

## 7. Your `OSMParser.cpp` — Complete Line-by-Line Walkthrough

```cpp
#include "OSMParser.hpp"         // Our own header — declares the class
#include <unordered_map>         // For node_map (osm_id → GeoNode)
#include <unordered_set>         // For VALID_HIGHWAY_TYPES lookup table
#include <stdexcept>             // For std::runtime_error
#include <algorithm>             // For std::max
#include <iostream>              // For potential debug output
```

---

```cpp
static const std::unordered_set<std::string> VALID_HIGHWAY_TYPES = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service",
    "motorway_link", "trunk_link", "primary_link",
    "secondary_link", "tertiary_link", "living_street", "road"
};
```
**`static` here means file-scoped** — this variable exists only within `OSMParser.cpp` and is not visible to other `.cpp` files. `const` means it never changes. `unordered_set` gives O(1) average lookup — fast membership test for the filter.

---

```cpp
bool OSMParser::isHighway(const pugi::xml_node& way) {
```
Takes a `const xml_node&` — a reference to an existing DOM node (no copy). `const` because we only read from it.

```cpp
    for (pugi::xml_node tag = way.child("tag");
         tag;
         tag = tag.next_sibling("tag")) {
```
The classic pugixml iteration loop:
1. **Init:** `tag = way.child("tag")` — get first `<tag>` child
2. **Condition:** `tag` — stops when `tag` is null (no more siblings)
3. **Increment:** `tag = tag.next_sibling("tag")` — advance to next `<tag>`

```cpp
        if (std::string(tag.attribute("k").value()) == "highway") {
```
`tag.attribute("k")` → finds the `k="..."` attribute
`.value()` → returns e.g. `"highway"` as `const char*`
`std::string(...)` → converts to `std::string` for `==` comparison

```cpp
            std::string v = tag.attribute("v").value();
            if (VALID_HIGHWAY_TYPES.find(v) != VALID_HIGHWAY_TYPES.end()) {
                return true;
            }
```
Read the `v="..."` attribute and check if it's in our allowlist. `unordered_set::find()` returns `end()` if not found.

```cpp
        }
    }
    return false;  // No highway tag found → not a road
}
```

---

```cpp
void OSMParser::parse(
    const std::string& filepath,
    Graph<int, double>& graph,
    std::vector<GeoNode>& nodes,
    IDMapper& mapper
) {
```
All four output parameters are **passed by reference** (`&`) — the function modifies the caller's variables directly, rather than returning copies. This is efficient for large objects.

```cpp
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file(filepath.c_str());
```
`xml_document` is stack-allocated (destroyed when function returns). `load_file` reads the entire `.osm` file and builds the DOM tree. `.c_str()` converts `std::string` to `const char*`.

```cpp
    if (!result) {
        throw std::runtime_error("Failed to parse OSM file: "
                                  + std::string(result.description()));
    }
```
If parsing failed (file not found, malformed XML), throw with a descriptive message. `result.description()` returns something like `"Error reading file"`.

```cpp
    pugi::xml_node osm_root = doc.child("osm");
    if (!osm_root) {
        throw std::runtime_error("Invalid OSM file: missing <osm> root element");
    }
```
Even if XML is valid, this checks that the root element is actually `<osm>`. If someone accidentally passes a different XML file (e.g. a config file), this catches it early.

---

**PASS 1 — Collect all nodes:**
```cpp
    std::unordered_map<long long, GeoNode> node_map;
    for (pugi::xml_node node = osm_root.child("node");
         node;
         node = node.next_sibling("node")) {

        long long id  = node.attribute("id").as_llong();
        double    lat = node.attribute("lat").as_double();
        double    lon = node.attribute("lon").as_double();
        node_map[id] = GeoNode{id, lat, lon};
    }
```
`node_map` is a local temporary. After parsing, it's discarded — the data gets moved into `nodes[]` (indexed by dense ID). This map uses `long long` keys because OSM IDs are 64-bit.

---

**PASS 2 — Build graph from ways:**
```cpp
    for (pugi::xml_node way = osm_root.child("way");
         way;
         way = way.next_sibling("way")) {

        if (!isHighway(way)) continue;   // Skip rivers, buildings, etc.
```
Start iterating `<way>` elements. Skip any way that lacks a valid `highway` tag.

```cpp
        bool oneway = isOneway(way);

        std::vector<long long> ref_sequence;
        for (pugi::xml_node nd = way.child("nd");
             nd;
             nd = nd.next_sibling("nd")) {
            ref_sequence.push_back(nd.attribute("ref").as_llong());
        }
```
Collect the ordered list of node references from `<nd ref="..."/>` elements. `ref_sequence` might be e.g. `{1001, 1002, 1003}` for way 2001.

```cpp
        if (ref_sequence.size() < 2) continue;
```
A way with only one node cannot form an edge. Skip it gracefully.

```cpp
        for (size_t i = 0; i < ref_sequence.size() - 1; i++) {
            long long osm_u = ref_sequence[i];
            long long osm_v = ref_sequence[i + 1];

            if (node_map.find(osm_u) == node_map.end() ||
                node_map.find(osm_v) == node_map.end()) {
                continue;  // Node referenced but not defined — skip gracefully
            }
```
A robustness check: if the OSM file references a node ID that wasn't in the `<node>` list (truncated extract), skip this edge rather than crashing.

```cpp
            int dense_u = mapper.getOrCreate(osm_u);
            int dense_v = mapper.getOrCreate(osm_v);
```
Convert OSM IDs → dense sequential IDs. If this is the first time we see `osm_u`, it gets a new dense ID (0, 1, 2, ...). If we've seen it before, we get the same ID back.

```cpp
            int max_id = std::max(dense_u, dense_v);
            if (static_cast<int>(nodes.size()) <= max_id) {
                nodes.resize(max_id + 1);
            }
            nodes[dense_u] = node_map[osm_u];
            nodes[dense_v] = node_map[osm_v];
```
Ensure `nodes[]` is large enough, then fill the coordinate data at the dense index positions.

```cpp
            double weight = haversine::distance(node_map[osm_u], node_map[osm_v]);
            graph.addEdge(dense_u, dense_v, weight, !oneway);
        }
    }
```
Compute the real-world distance (in km) using the Haversine formula and add it as a weighted edge. `!oneway` = `true` → bidirectional; `false` → one-directional.

---

## 8. Two-Pass Parsing — Why It Is Necessary

A critical design decision in `OSMParser` is parsing the file conceptually in **two passes**: first all `<node>` elements, then all `<way>` elements.

**Why?** Consider this perfectly valid OSM file structure:

```xml
<osm>
    <way id="2001">
        <nd ref="1001"/>          <!-- References node 1001 -->
        <nd ref="1002"/>          <!-- References node 1002 -->
        <tag k="highway" v="primary"/>
    </way>

    <node id="1001" lat="22.31" lon="87.31"/>   <!-- Defined AFTER the way! -->
    <node id="1002" lat="22.32" lon="87.32"/>
</osm>
```

**The nodes come AFTER the way that references them.**

In the official OSM format, nodes are supposed to appear before ways, but:
- Real OSM exports from various tools don't always guarantee this order
- Bounding-box extracts can rearrange elements
- Relations can reference nodes defined much later

**Without two-pass:**
A naive single-pass parser would encounter `<nd ref="1001"/>`, look up node 1001 in `node_map`, find nothing (not parsed yet), and either crash or skip the edge.

**With two-pass:**
Pass 1 builds the complete `node_map` first. By the time Pass 2 processes any `<way>`, ALL nodes are already available for lookup.

> **Implementation note:** pugixml's DOM-based approach actually makes this straightforward — the entire document is in memory after `load_file()`, so you can iterate `<node>` children first and `<way>` children second, regardless of their order in the file.

---

## 9. How pugixml Gets Into Your Project (CMake FetchContent)

Your project uses CMake's `FetchContent` module to automatically download and compile pugixml at build time. You don't install it manually.

```cmake
# CMakeLists.txt
include(FetchContent)

FetchContent_Declare(
    pugixml                                      # Name for this dependency
    GIT_REPOSITORY https://github.com/zeux/pugixml.git  # Source repo
    GIT_TAG        master                        # Branch/tag to use
)

FetchContent_MakeAvailable(pugixml)              # Download + compile
```

**What happens when you run `cmake ..`:**
1. CMake checks if pugixml is already cached in `build/_deps/`
2. If not, it clones the GitHub repository
3. It compiles pugixml as a static library
4. It makes `pugixml` available as a CMake target

**In `apps/CMakeLists.txt`** (the routing application):
```cmake
target_link_libraries(routing_engine PRIVATE pugixml)
```
This tells the linker to include the pugixml static library in the final executable.

**Result:** `#include <pugixml.hpp>` works in any `.cpp` file that links against pugixml.

---

## 10. pugixml vs Alternatives

| Library | Language | Speed | API Style | Notes |
|---------|----------|-------|-----------|-------|
| **pugixml** ✓ | C++ | Very fast | DOM | Your choice — lightweight, no deps |
| libxml2 | C | Fast | DOM + SAX | Complex API, requires install |
| TinyXML2 | C++ | Moderate | DOM | Simpler API, slightly slower |
| RapidXML | C++ | Fastest | DOM (in-place) | Destructive parsing, less safe |
| Expat | C | Very fast | SAX/event | Streaming, low memory, complex use |
| Qt XML | C++ | Fast | DOM | Requires entire Qt framework |

**SAX vs DOM:**
- **DOM** (pugixml's approach): Load entire file into memory as a tree. Easy to navigate, good for files that fit in RAM (your OSM files).
- **SAX** (event-based): Process file element-by-element as they stream. Uses very little memory, but harder to write (especially for two-pass logic like yours).

For your use case (OSM files up to ~200 MB, need two-pass access), pugixml's DOM approach is the right choice.

---

## 11. Common XML Errors and What They Look Like

Understanding parse errors helps you debug bad OSM files:

**Error: Unclosed tag**
```xml
<way id="2001">
    <nd ref="1001"/>
<!-- missing </way> -->
<osm>
```
→ pugixml: `"Tag mismatch"` — you'll see this in `result.description()`

**Error: Attribute without quotes**
```xml
<node id=1001 lat=22.31/>   <!-- WRONG: values need quotes -->
```
→ pugixml: `"Attribute quote not closed"` or `"Attribute value missing"`

**Error: Wrong root element**
```xml
<map version="1.0">...</map>   <!-- Not <osm> -->
```
→ `doc.child("osm")` returns null → your code throws `"Invalid OSM file: missing <osm> root element"`

**Error: File not found**
```
OSMParser::parse("nonexistent.osm", ...)
```
→ `load_file()` fails → `result.description()` = `"Error reading file"` → your code throws with that message

---

## 12. Quick Reference Cheat Sheet

```
XML CONCEPT        SYNTAX                      EXAMPLE IN sample.osm
───────────────────────────────────────────────────────────────────────
Element            <name attr="val"/>          <node id="1001" lat="..."/>
Attribute          name="value"                id="1001"
Root element       First element in file       <osm version="0.6">
Child elements     Nested inside parent        <nd ref="1001"/> inside <way>
Sibling elements   Same parent                 All <node>s are siblings
Comment            <!-- text -->               <!-- Disconnected node -->
Self-closing       <name/>                     <node .../>, <nd .../>, <tag .../>
───────────────────────────────────────────────────────────────────────
PUGIXML FUNCTION   WHAT IT RETURNS             USED FOR
───────────────────────────────────────────────────────────────────────
doc.load_file()    xml_parse_result            Load .osm file into memory
doc.child("osm")   xml_node                    Get root <osm> element
node.child("nd")   xml_node (first child)      Start iterating <nd> elements
node.next_sibling  xml_node (or null)          Advance to next same-name element
node.attribute("k").value()   const char*      Read k="highway"
node.attribute("id").as_llong()  long long     Read id="1001" as 64-bit int
node.attribute("lat").as_double()  double      Read lat="22.31" as float
───────────────────────────────────────────────────────────────────────
```

---

*Previous: [01 — OpenStreetMap Explained](./01_OSM_explained.md)*
*Next: [03 — GeoJSON Format](./03_GeoJSON_explained.md)*
