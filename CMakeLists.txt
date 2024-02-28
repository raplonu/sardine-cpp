cmake_minimum_required(VERSION 3.27)

project(sardine VERSION 0.1.0 LANGUAGES CXX)

add_compile_options (-fdiagnostics-color=always -fconcepts-diagnostics-depth=6)

add_library(sardine
    src/region/host.cpp
    src/region/host/manager.cpp
    src/url.cpp
    # src/utility.cpp
    # src/managed.cpp
    # src/managed/manager.cpp
    # src/json.cpp
    # src/context.cpp
    # src/value/json.cpp
    # src/region/device.cpp
    # src/region/device/manager.cpp
    # src/buffer/adaptor.cpp


    # src/shm/json/utility.cpp
    # src/shm/json.cpp
    # src/shm/managed/manager.cpp
    # src/shm/semaphore/manager.cpp
    # # src/shm/managed/manager.cpp
)

target_include_directories(sardine PUBLIC include)

target_compile_features(sardine PUBLIC cxx_std_20)

target_compile_options(sardine PRIVATE -Wall -Wextra -pedantic -Werror -Wno-unused-parameter -Wno-unused-but-set-variable)

find_package(emu REQUIRED COMPONENTS core cuda)
find_package(jsoncons REQUIRED)
find_package(Boost REQUIRED)
find_package(PkgConfig REQUIRED)

# pkg_check_modules(OCTOPUS IMPORTED_TARGET REQUIRED octopus=2.0.0)

target_link_libraries(sardine PUBLIC
    emu::emu
    jsoncons
    Boost::boost
    # PkgConfig::OCTOPUS
)

install(TARGETS sardine)
install(DIRECTORY include/sardine DESTINATION include)

add_executable(sardine_main src/main.cpp)

target_compile_options(sardine_main PRIVATE -Wall -Wextra -pedantic -Werror -Wno-unused-parameter -Wno-unused-but-set-variable -Wno-unused-variable)

target_link_libraries(sardine_main PUBLIC sardine)

########################################################################
#
# Test
#
include(CTest)
if (BUILD_TESTING)
    add_subdirectory(test)
endif()
