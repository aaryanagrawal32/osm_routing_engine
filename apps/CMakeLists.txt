# OSM Routing Application
add_executable(osm_router routing/main_routing.cpp
                         ${CMAKE_SOURCE_DIR}/src/osm/OSMParser.cpp
                         ${CMAKE_SOURCE_DIR}/src/osm/GeoJSONExporter.cpp)

target_include_directories(osm_router PRIVATE
    ${CMAKE_SOURCE_DIR}/include      # Graph, AStar, Timer (this repo)
    ${CMAKE_SOURCE_DIR}/include/osm  # OSM-specific headers
    ${CMAKE_SOURCE_DIR}/include/algorithms
)

target_link_libraries(osm_router
    pugixml                          # XML parsing
)

target_compile_options(osm_router PRIVATE -Wall -Wextra -O2)
