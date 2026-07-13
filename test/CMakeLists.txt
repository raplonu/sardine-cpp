cmake_minimum_required(VERSION 3.18)

enable_testing()

find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(sardinetest
    lib/main.cpp

    # Core sardine features
    # src/mapping_test.cpp
    lib/json_test.cpp
    # src/view_test.cpp
    lib/sync/barrier_test.cpp
    lib/sync/spin_lock_test.cpp

    # Memory package: regions, claiming, mappers
    lib/memory/from_manifest_test.cpp
    lib/region/host_test.cpp
    lib/region/managed_test.cpp
    lib/region/cache_test.cpp

    # Buffer layer
    lib/buffer/box_test.cpp
    lib/buffer/producer_consumer_test.cpp
)

target_include_directories(sardinetest PRIVATE include)

target_link_libraries(sardinetest PRIVATE GTest::gtest sardine)

gtest_discover_tests(sardinetest)
