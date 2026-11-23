add_executable(geometry_tests
    geometry_tests.cpp
)

target_link_libraries(geometry_tests PRIVATE packing)

add_test(
    NAME GeometryTests
    COMMAND geometry_tests
)