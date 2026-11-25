cmake_minimum_required(VERSION 3.20)

project(3d_bin_packing
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Library
add_library(packing
    src/geometry/Box.cpp
    src/geometry/Container.cpp
    src/io/InstanceReader.cpp
    src/io/ResultWriter.cpp
    src/algorithms/GreedyNaive.cpp
    src/Checker.cpp
)

target_include_directories(packing
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

# Main executable
add_executable(packing_solver
    src/main.cpp
)

target_link_libraries(packing_solver PRIVATE packing)

# Tests
enable_testing()
add_subdirectory(tests)