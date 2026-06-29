cmake_minimum_required(VERSION 3.18)

enable_testing()

find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(sardinetest
    src/main.cpp

    # Core sardine features
    # src/mapping_test.cpp
    # src/json_test.cpp
    # src/url_test.cpp
    # src/view_test.cpp
    src/sync/barrier_test.cpp
    src/sync/spin_lock_test.cpp

    # Memory package: regions, claiming, mappers
    src/memory/cache_test.cpp
    src/memory/managed_test.cpp
    src/memory/custom_type_test.cpp
    src/memory/claim_mapper_test.cpp
    src/region/host_test.cpp
    src/region/managed_test.cpp
    src/region/cache_test.cpp
    # src/memory/embedded_test.cpp
    # src/memory/device_shm_test.cpp

    # Buffer layer
    src/buffer/box_test.cpp
    # src/buffer/producer_consumer_test.cpp
)

target_include_directories(sardinetest PRIVATE include)

target_link_libraries(sardinetest PRIVATE GTest::gtest sardine)

gtest_discover_tests(sardinetest)
