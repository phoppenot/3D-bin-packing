include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

FetchContent_MakeAvailable(googletest)

add_executable(tests
    GeometryTests.cpp
    InstanceReaderTests.cpp
    AABBTests.cpp
    AABBTreeTests.cpp
    SearchTests.cpp
)

target_link_libraries(tests
    PRIVATE
        project_warnings
        packing_core
        packing_io
        GTest::gtest_main
)

target_compile_definitions(tests PRIVATE
    TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

include(GoogleTest)
gtest_discover_tests(tests)