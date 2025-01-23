cmake_minimum_required(VERSION 3.27)

project(cpp-hello-world VERSION 0.1.0 LANGUAGES CXX)

add_executable(cpp-hello-world src/main.cpp)

find_package(sardine REQUIRED)

target_link_libraries(cpp-hello-world PUBLIC sardine::sardine)

target_compile_features(cpp-hello-world PUBLIC cxx_std_20)
