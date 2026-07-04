include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

foreach(test_file
    test_graph
    test_idmapper
    test_haversine
    test_parser
    test_routing
)
    add_executable(${test_file} ${test_file}.cpp)
    target_include_directories(${test_file} PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/osm
        ${CMAKE_SOURCE_DIR}/include/algorithms
    )
    
    if("${test_file}" STREQUAL "test_parser" OR "${test_file}" STREQUAL "test_routing")
        target_sources(${test_file} PRIVATE 
            ${CMAKE_SOURCE_DIR}/src/osm/OSMParser.cpp
            ${CMAKE_SOURCE_DIR}/src/osm/GeoJSONExporter.cpp
        )
    endif()

    target_link_libraries(${test_file} GTest::gtest_main pugixml)
    add_test(NAME ${test_file} COMMAND ${test_file})
endforeach()
