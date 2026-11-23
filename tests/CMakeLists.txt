include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

FetchContent_MakeAvailable(googletest)

add_executable(geometry_tests
    GeometryTests.cpp
)

target_link_libraries(geometry_tests
    PRIVATE
    packing
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(geometry_tests)