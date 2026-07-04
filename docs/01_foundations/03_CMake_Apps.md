# 03 — apps/CMakeLists.txt

**Source file:** [apps/CMakeLists.txt](../../apps/CMakeLists.txt)
**Role:** Defines and configures the `osm_router` command-line executable, linking all the compiled `.cpp` source files and third-party libraries needed to run the full routing pipeline.

---

## Part 0 — Prerequisites

This file relies on CMake targets already created in the root `CMakeLists.txt` (specifically `pugixml`, which was fetched via `FetchContent_MakeAvailable`).

| Term | What it means |
|---|---|
| `add_executable(name files...)` | Compiles all listed source files and links them into one named binary |
| `target_include_directories` | Adds include paths (`-I`) so `#include "Header.hpp"` works without full paths |
| `target_link_libraries` | Links pre-built static/shared libraries into the target |
| `target_compile_options` | Adds extra compiler flags to just this specific target |
| `PRIVATE` | Flags/paths apply to THIS target only, not propagated to any consumer |
| `${CMAKE_SOURCE_DIR}` | Built-in CMake variable — always the absolute path to the root of the project |

---

## Part 1 — Line-by-Line Walkthrough

```cmake
# OSM Routing Application
add_executable(osm_router routing/main_routing.cpp
                         ${CMAKE_SOURCE_DIR}/src/osm/OSMParser.cpp
                         ${CMAKE_SOURCE_DIR}/src/osm/GeoJSONExporter.cpp)
```
**`add_executable`** — creates the `osm_router` build target. CMake will compile all three `.cpp` files and link them together into a single binary called `osm_router.exe` (Windows) or `osm_router` (Linux/Mac).

Why three files?
- `routing/main_routing.cpp` — the entry point (`main()`)
- `OSMParser.cpp` — the XML parsing implementation (not header-only)
- `GeoJSONExporter.cpp` — the GeoJSON serialization implementation (not header-only)

Header-only files (`Graph.hpp`, `AStar.hpp`, `IDMapper.hpp`, `Haversine.hpp`, `Timer.hpp`) do NOT appear here — they are compiled into whichever `.cpp` files `#include` them.

`${CMAKE_SOURCE_DIR}` is an absolute path to the project root, e.g., `/path/to/OSM_routing_engine`. This is needed because `apps/CMakeLists.txt` is in the `apps/` subdirectory — relative paths like `src/osm/...` would be resolved relative to `apps/`, which is wrong.

```cmake
target_include_directories(osm_router PRIVATE
    ${CMAKE_SOURCE_DIR}/include      # Graph, AStar, Timer (this repo)
    ${CMAKE_SOURCE_DIR}/include/osm  # OSM-specific headers
    ${CMAKE_SOURCE_DIR}/include/algorithms
)
```
**Built-in command.** Adds three `-I` include search paths so `main_routing.cpp` can write `#include "OSMParser.hpp"` instead of `#include "../../include/osm/OSMParser.hpp"`. The comments explain which headers each path provides.

```cmake
target_link_libraries(osm_router
    pugixml                          # XML parsing
)
```
**Built-in command.** Links the `pugixml` CMake target into `osm_router`. The `pugixml` target was created by `FetchContent_MakeAvailable(pugixml)` in the root `CMakeLists.txt` and includes the `pugixml-static` library binary and its own include directories automatically.

```cmake
target_compile_options(osm_router PRIVATE -Wall -Wextra -O2)
```
**Built-in command.** Applies these compiler flags *specifically* to the `osm_router` target. While the root `CMakeLists.txt` also calls `add_compile_options(-Wall -Wextra -O2)` globally, this line makes the intent explicit for the application target — zero warnings, optimized binary.

---

## Part 2 — Worked Example: Compilation Units

Running `cmake --build build` for `osm_router` triggers these individual compiler invocations:

```text
g++ -Wall -Wextra -O2 -I.../include -I.../include/osm -I.../include/algorithms
    -c apps/routing/main_routing.cpp -o main_routing.cpp.obj

g++ -Wall -Wextra -O2 -I.../include -I.../include/osm ...
    -c src/osm/OSMParser.cpp -o OSMParser.cpp.obj

g++ -Wall -Wextra -O2 -I.../include -I.../include/osm ...
    -c src/osm/GeoJSONExporter.cpp -o GeoJSONExporter.cpp.obj

g++ main_routing.cpp.obj OSMParser.cpp.obj GeoJSONExporter.cpp.obj
    -lpugixml-static -o build/apps/osm_router.exe
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| Multiple sources in `add_executable` | Links non-header-only `.cpp` files into one binary |
| `${CMAKE_SOURCE_DIR}` | Avoids relative path confusion in subdirectory `CMakeLists.txt` |
| Header-only files not listed | Templates and `inline` functions live entirely in `.hpp` files |
| `pugixml` as CMake target | Automatically carries its own include dirs — no manual `-I` needed |
