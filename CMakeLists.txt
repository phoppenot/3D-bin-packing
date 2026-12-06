cmake_minimum_required(VERSION 3.24)

project(3d_bin_packing
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# Compiler warnings
add_library(project_warnings INTERFACE)

target_compile_options(project_warnings
    INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
)

# Libraries
add_library(packing_core STATIC
    src/geometry/Box.cpp
    src/geometry/Container.cpp
    src/geometry/AABB.cpp
    src/geometry/EmptySpaces.cpp
    src/algorithms/GreedyNaive.cpp
    src/algorithms/GreedyExtremePoints.cpp
    src/algorithms/BeamSearch.cpp
    src/algorithms/BoxOrdering.cpp
    src/algorithms/PartialPacking.cpp
    src/algorithms/Scores.cpp
    src/algorithms/Evaluations.cpp
    src/algorithms/beam/ExtensionSelection.cpp
    src/metrics/Metrics.cpp
    src/Checker.cpp
)

target_include_directories(packing_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)


target_link_libraries(packing_core
    PRIVATE
        project_warnings
)

add_library(packing_io STATIC
    src/io/ResultWriter.cpp
    src/io/InstanceReader.cpp
)

find_package(nlohmann_json REQUIRED)

target_link_libraries(packing_io
    PUBLIC
        packing_core
    PRIVATE
        project_warnings
        nlohmann_json::nlohmann_json
)


# Main executable
add_executable(packing_solver src/main.cpp)

target_link_libraries(packing_solver
    PRIVATE
        project_warnings
        packing_core
        packing_io
)

# Tests
enable_testing()
add_subdirectory(tests)