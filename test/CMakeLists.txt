cmake_minimum_required(VERSION 3.18)

find_package(GTest REQUIRED)

add_executable(sardine_test
    src/test.cpp
)

target_link_libraries(sardine_test PRIVATE
    GTest::gtest GTest::gtest_main sardine
)

add_test(NAME sardine_test
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/test
    COMMAND sardine_test
)