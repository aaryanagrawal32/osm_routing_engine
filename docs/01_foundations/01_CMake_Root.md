# 01 — CMakeLists.txt (Root)

**Source file:** [CMakeLists.txt](../../CMakeLists.txt)
**Complexity:** O(1) — build configuration, no runtime logic
**Role:** The entry point for the entire build system. It fetches third-party libraries automatically and wires together the two build sub-trees (the application and the tests).

---

## Part 0 — Prerequisites: What is CMake?

CMake is a **meta-build system** — it does not compile code directly, but generates the actual build files (Makefiles on Linux, `.sln` on Windows) that tools like `make` or `ninja` then execute.

A CMake project is configured with `cmake -B build` (generates the build system into a `build/` folder) and then built with `cmake --build build`.

**Key CMake concepts used in this file:**

| Term | What it is |
|---|---|
| `cmake_minimum_required` | Declares the oldest CMake version this file is compatible with |
| `project()` | Names the project and sets its version metadata |
| `set(VAR value)` | Assigns a value to a CMake variable |
| `add_compile_options()` | Adds compiler flags that apply to all targets in scope |
| `include(Module)` | Loads a CMake module (built-in or custom) |
| `FetchContent_Declare` | Registers a remote dependency to download |
| `FetchContent_MakeAvailable` | Actually downloads and makes the dependency available |
| `add_subdirectory(path)` | Tells CMake to also process a `CMakeLists.txt` in a subdirectory |
| `enable_testing()` | Activates the `ctest` test discovery system |

---

## Part 1 — Line-by-Line Walkthrough

```cmake
cmake_minimum_required(VERSION 3.15)
```
**Built-in command.** Tells CMake "this file requires CMake 3.15 or higher." CMake will error out on older versions. `3.15` is the minimum that guarantees `FetchContent` works reliably.

```cmake
project(OSMRoutingEngine VERSION 1.0)
```
**Built-in command.** Names the project `OSMRoutingEngine` and sets `PROJECT_VERSION` to `1.0`. This name appears in IDE project explorers and generated build files.

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
```
**Built-in variables.** `CMAKE_CXX_STANDARD` is a special global variable CMake reads to pass `-std=c++17` to the compiler. `CMAKE_CXX_STANDARD_REQUIRED True` means CMake will error (not silently fall back) if the compiler does not support C++17. We need C++17 specifically for `std::filesystem` and structured bindings (`auto [f, node] = ...`).

```cmake
add_compile_options(-Wall -Wextra -O2)
```
**Built-in command.** Appends these flags to every compilation unit:
- `-Wall` — enables a standard set of compiler warnings (unused variables, type mismatches, etc.)
- `-Wextra` — enables extra warnings beyond `-Wall`
- `-O2` — optimizes the output binary for speed (level 2 out of 3)

```cmake
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
```
**Workaround.** The `pugixml` library's own `CMakeLists.txt` uses `cmake_minimum_required(VERSION 2.8)` — which is too old and causes a deprecation warning in modern CMake. Setting `CMAKE_POLICY_VERSION_MINIMUM` prevents the warning from propagating. `CACHE STRING "" FORCE` writes this variable into the persistent CMake cache, overriding any previous value.

```cmake
include(FetchContent)
```
**Built-in command.** Loads the `FetchContent` CMake module — a built-in module that handles downloading dependencies from the internet during the configure step.

```cmake
FetchContent_Declare(
    pugixml
    GIT_REPOSITORY https://github.com/zeux/pugixml.git
    GIT_TAG        v1.13
)
```
**Built-in command (from `FetchContent` module).** Registers a dependency called `pugixml` and tells CMake where to get it. `GIT_TAG v1.13` pins it to a specific release so the build is reproducible. Nothing is downloaded yet at this point.

```cmake
FetchContent_MakeAvailable(pugixml)
```
**Built-in command.** Actually clones the repository (if not already cached), configures it, and makes its CMake targets (like `pugixml-static`) available to link against. After this line, other targets can write `target_link_libraries(my_target pugixml)`.

```cmake
add_subdirectory(apps)
```
**Built-in command.** Tells CMake to enter the `apps/` folder and process its `CMakeLists.txt`. This is how the `osm_router` executable target gets defined. Order matters — we need `pugixml` available before `apps/` is processed since the executable links it.

```cmake
enable_testing()
```
**Built-in command.** Activates the CTest test framework. After this line, `add_test()` calls in sub-directories will register tests that `ctest` can discover and run.

```cmake
add_subdirectory(tests/osm)
```
**Built-in command.** Enters `tests/osm/` and processes its `CMakeLists.txt` where all five test executables are defined.

---

## Part 2 — Worked Example: Build Dependency Tree

When you run `cmake -B build`, CMake processes files in this order:

```text
CMakeLists.txt (root)
  │
  ├─ FetchContent downloads pugixml v1.13 → build/_deps/pugixml-src/
  │
  ├─ add_subdirectory(apps)
  │     └─ apps/CMakeLists.txt → defines target: osm_router
  │           links pugixml (already available)
  │
  └─ add_subdirectory(tests/osm)
        └─ tests/osm/CMakeLists.txt
              FetchContent downloads googletest v1.14.0
              defines targets: test_graph, test_idmapper, test_haversine,
                               test_parser, test_routing
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `FetchContent` | Zero-install dependency management — no `apt install` needed |
| `CMAKE_CXX_STANDARD 17` | Enables `std::filesystem`, structured bindings, `std::optional` |
| `-Wall -Wextra -O2` | Zero-warning policy + optimized binary |
| `add_subdirectory` | Modular build — each folder owns its own `CMakeLists.txt` |
| `enable_testing` | Hooks into `ctest` for one-command test running |
