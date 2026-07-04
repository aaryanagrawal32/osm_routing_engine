cmake_minimum_required(VERSION 3.15)
project(OSMRoutingEngine VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler flags
add_compile_options(-Wall -Wextra -O2)

# Workaround for newer CMake versions rejecting old cmake_minimum_required
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

# Fetch pugixml for OSM XML parsing — no system install needed
include(FetchContent)
FetchContent_Declare(
    pugixml
    GIT_REPOSITORY https://github.com/zeux/pugixml.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(pugixml)

# Routing application
add_subdirectory(apps)

# Tests — see tests/osm/CMakeLists.txt for how gtest itself is fetched
enable_testing()
add_subdirectory(tests/osm)
