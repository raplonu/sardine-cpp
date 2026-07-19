cmake_minimum_required(VERSION 3.18)

enable_testing()

find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(sardinetest
    main.cpp

    # Core sardine features
    # mapping_test.cpp
    json_test.cpp
    # view_test.cpp
    sync/barrier_test.cpp
    sync/spin_lock_test.cpp

    # Memory package: regions, claiming, mappers
    memory/from_manifest_test.cpp
    region/host_test.cpp
    region/managed_test.cpp
    region/managed_tensor_test.cpp
    region/cache_test.cpp

    # Buffer layer
    buffer/box_test.cpp
    buffer/producer_consumer_test.cpp
    buffer/ring_producer_consumer_test.cpp
)

target_include_directories(sardinetest PRIVATE include)

target_link_libraries(sardinetest PRIVATE GTest::gtest sardine)

gtest_discover_tests(sardinetest)
