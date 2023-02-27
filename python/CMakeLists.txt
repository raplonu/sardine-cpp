cmake_minimum_required(VERSION 3.18)

message(STATUS "sardine wrap - configuring")

project(_sardine VERSION 0.1 LANGUAGES CXX)

find_package(pybind11 REQUIRED)

if (PYBIND11_PYTHON_VERSION)
    message(STATUS "Python version: ${PYBIND11_PYTHON_VERSION}")
endif()

pybind11_add_module(_sardine MODULE
    src/_sardine.cpp
    src/json.cpp
    src/ipc/json_shm.cpp
    src/cast/url.cpp
)

target_include_directories(_sardine PUBLIC include)

target_link_libraries(_sardine PRIVATE sardine)

install(TARGETS _sardine LIBRARY DESTINATION .)
