cmake_minimum_required(VERSION 3.18)

project(sardine VERSION 0.1.0 LANGUAGES CXX)

option(sardine_build_test   "Build unit test"      OFF)

add_library(sardine
    # src/centroider.cpp
    # src/registry.cpp
    src/url.cpp
    # src/shm_manager.cpp
    src/ipc/shm.cpp
    src/ipc/managed_shm.cpp
    src/ipc/json.cpp
    src/ipc/host_region.cpp
    src/ipc/semaphore.cpp
    src/argument/json.cpp
    src/utility.cpp
)

target_include_directories(sardine PUBLIC include)

target_compile_features(sardine PUBLIC cxx_std_20)

target_compile_options(sardine PRIVATE -Wall -Wextra -pedantic -Werror -Wno-unused-parameter -Wno-unused-but-set-variable)

find_package(fmt REQUIRED)
find_package(jsoncons REQUIRED)
find_package(Boost REQUIRED)
# find_package(taskflow REQUIRED)
find_package(emu  REQUIRED)
find_package(TE REQUIRED)
find_package(CUDAToolkit REQUIRED)
find_package(PkgConfig REQUIRED)


# pkg_check_modules(OCTOPUS IMPORTED_TARGET REQUIRED octopus=2.0.0)

target_link_libraries(sardine PUBLIC
    fmt::fmt
    emu::emu
    # half::half
    # CUDA::cudart
    # CUDA::cublas
    jsoncons
    # Taskflow::Taskflow
    # pybind11::headers
    # pybind11::python_headers
    Boost::boost
    TE::TE
    # PkgConfig::OCTOPUS
)

add_executable(sardine_main src/main.cpp)

target_compile_options(sardine_main PRIVATE -Wall -Wextra -pedantic -Werror -Wno-unused-parameter -Wno-unused-but-set-variable -Wno-unused-variable)

target_link_libraries(sardine_main PUBLIC sardine)

add_subdirectory(python)

if (sardine_build_test)
    enable_testing()
    add_subdirectory(test)
endif()