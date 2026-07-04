# 02 — tests/osm/CMakeLists.txt

**Source file:** [tests/osm/CMakeLists.txt](../../tests/osm/CMakeLists.txt)
**Role:** Fetches GoogleTest from the internet, then builds all five test executables and registers them with `ctest` using a reusable `foreach` loop.

---

## Part 0 — Prerequisites

**GoogleTest (GTest)** is Google's open-source C++ unit testing framework. It compiles as a static library (`GTest::gtest_main`) that your test `.cpp` files link against.

| Term | What it means |
|---|---|
| `FetchContent` | CMake module to download dependencies on first configure |
| `foreach(var list)` / `endforeach()` | CMake loop — iterates `var` over each item in `list` |
| `add_executable(name files...)` | Compiles listed source files into an executable binary |
| `target_include_directories` | Adds `-I<path>` flags so `#include` can find headers |
| `target_sources` | Adds extra `.cpp` files to an already-defined target |
| `target_link_libraries` | Links compiled libraries into the target |
| `add_test(NAME n COMMAND cmd)` | Registers a test with `ctest`; running `ctest` will execute `cmd` |
| `PRIVATE` visibility | Include paths / sources are only for *this* target, not propagated to dependents |
| `STREQUAL` | CMake string comparison operator |

---

## Part 1 — Line-by-Line Walkthrough

```cmake
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
```
**`include(FetchContent)`** — loads the `FetchContent` CMake module (same as in root).
**`FetchContent_Declare`** — registers the `googletest` dependency pointing to the official Google repository, pinned to release tag `v1.14.0` for reproducibility.

```cmake
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
```
**Windows compatibility fix.** On Windows, MSVC links either the "debug" or "release" runtime (`/MD` vs `/MDd`). This variable tells GoogleTest's own build to always use the same runtime as our project, preventing linker errors about mismatched CRT.

```cmake
FetchContent_MakeAvailable(googletest)
```
**Built-in command.** Downloads and builds GoogleTest. After this, the CMake targets `GTest::gtest`, `GTest::gtest_main`, `GTest::gmock`, and `GTest::gmock_main` are available.

```cmake
enable_testing()
```
**Built-in command.** Required here as well (not just in the root) because CTest needs to be enabled in the same `CMakeLists.txt` scope where `add_test` will be called.

```cmake
foreach(test_file
    test_graph
    test_idmapper
    test_haversine
    test_parser
    test_routing
)
```
**CMake `foreach` loop.** The variable `test_file` will take each value in the list during each iteration. This DRY pattern avoids repeating the same boilerplate `add_executable` + `target_include_directories` + `target_link_libraries` + `add_test` block five times.

```cmake
    add_executable(${test_file} ${test_file}.cpp)
```
**Built-in command.** `${test_file}` is CMake variable interpolation. For the first iteration, this expands to `add_executable(test_graph test_graph.cpp)`. Each test binary is built from exactly one `.cpp` source file.

```cmake
    target_include_directories(${test_file} PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/osm
        ${CMAKE_SOURCE_DIR}/include/algorithms
    )
```
**Built-in command.** Adds three header search paths so tests can `#include` any project header without specifying the full path:
- `${CMAKE_SOURCE_DIR}/include` — finds `Graph.hpp`, `Timer.hpp`
- `${CMAKE_SOURCE_DIR}/include/osm` — finds `IDMapper.hpp`, `Haversine.hpp`, `OSMParser.hpp`, `GeoJSONExporter.hpp`
- `${CMAKE_SOURCE_DIR}/include/algorithms` — finds `AStar.hpp`

`PRIVATE` means these include paths are *not* forwarded to any target that links to this test (though tests aren't linked-to by anything else anyway).

```cmake
    if("${test_file}" STREQUAL "test_parser" OR "${test_file}" STREQUAL "test_routing")
        target_sources(${test_file} PRIVATE
            ${CMAKE_SOURCE_DIR}/src/osm/OSMParser.cpp
            ${CMAKE_SOURCE_DIR}/src/osm/GeoJSONExporter.cpp
        )
    endif()
```
**Conditional source inclusion.** `test_parser` and `test_routing` test the OSMParser and GeoJSONExporter respectively, which are not header-only — they have `.cpp` implementation files. Without adding these sources, the linker would report "undefined reference to `OSMParser::parse`". The other three tests (`test_graph`, `test_idmapper`, `test_haversine`) only use header-only code, so they don't need this.

```cmake
    target_link_libraries(${test_file} GTest::gtest_main pugixml)
```
**Built-in command.** Links two libraries:
- `GTest::gtest_main` — the GoogleTest framework + a `main()` function that discovers and runs all `TEST(...)` macros
- `pugixml` — needed for parser tests since `OSMParser.cpp` uses pugixml internally

```cmake
    add_test(NAME ${test_file} COMMAND ${test_file})
endforeach()
```
**`add_test`** — registers this executable as a named test with `ctest`. When you run `ctest --test-dir build`, CTest runs each registered command and reports pass/fail based on the exit code (`0` = pass, non-zero = fail). **`endforeach()`** closes the loop.

---

## Part 2 — Worked Example: What Happens During `cmake --build build`

For `test_routing`, the CMake loop expands to exactly this:

```cmake
add_executable(test_routing test_routing.cpp)
target_include_directories(test_routing PRIVATE
    .../include
    .../include/osm
    .../include/algorithms
)
target_sources(test_routing PRIVATE
    .../src/osm/OSMParser.cpp
    .../src/osm/GeoJSONExporter.cpp
)
target_link_libraries(test_routing GTest::gtest_main pugixml)
add_test(NAME test_routing COMMAND test_routing)
```

The compiler then sees three source files: `test_routing.cpp`, `OSMParser.cpp`, and `GeoJSONExporter.cpp`, links them with GTest and pugixml, and produces `build/tests/osm/test_routing.exe`.

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `foreach` loop | Avoids boilerplate repetition for 5 test targets |
| `GTest::gtest_main` | Provides the `main()` entrypoint — no need to write one yourself |
| Conditional `target_sources` | Only parser and routing tests need `.cpp` implementation files |
| `add_test` | Bridges CMake targets to `ctest` discovery |
| `PRIVATE` scope | Include paths don't leak into dependent targets |
