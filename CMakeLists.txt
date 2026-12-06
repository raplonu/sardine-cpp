cmake_minimum_required(VERSION 3.27)

project(sardine VERSION 0.1.0 LANGUAGES CXX)

# Always generates compile_commands.json. Used by clangd and other tools.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Toggled on by conanfile.py (via CMakeToolchain cache variable) when the
# Python wheel is being built. When ON we additionally build the pybind11
# extension and install everything under the `sardine` python package.
option(SARDINE_BUILD_PYTHON_MODULE "Build the _sardine Python extension" OFF)

if(SARDINE_BUILD_PYTHON_MODULE)
    # Extension and shared libs live next to each other in the sardine package
    # so the loader can resolve them with $ORIGIN.
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

# sardine compiles as shared to avoid singleton duplication.
add_library(sardine SHARED)

target_sources(sardine
    PRIVATE
        src/lib/region/host/package.cpp
        src/lib/region/host/utility.cpp
        src/lib/region/host.cpp
        src/lib/region/managed/package.cpp
        src/lib/region/managed/utility.cpp
        src/lib/region/managed.cpp
        src/lib/buffer/ring.cpp
        src/lib/buffer/base.cpp
        src/lib/buffer/issuer.cpp
        src/lib/memory_converter.cpp
        src/lib/error.cpp
        src/lib/type/dlpack.cpp
        src/lib/mapping_descriptor/interface.cpp
        src/lib/mapping_descriptor/default_mapping.cpp
        src/lib/region/cache.cpp
        src/lib/utility/sync/barrier.cpp
        src/lib/utility/sync/spin_lock.cpp
        src/lib/utility.cpp
        src/lib/memory/package.cpp
        src/lib/memory/pointer.cpp
        src/lib/memory/factory.cpp
        src/lib/sequenced/package.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            ${CMAKE_CURRENT_SOURCE_DIR}/include
        FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/cast/uuid.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/cast/json.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/type_mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/sardine_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/managed_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/buffer_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/host/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed/manager.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed/tensor.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/cache.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/host.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/sync.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/barrier.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/spin_lock.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/poly.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/issuer.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/base.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/json_fwd.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/json.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/dlpack.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sequenced/package.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/default_mapping.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/type_mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/package.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/pointer.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/factory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/config.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/logger.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/claim_info.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/context.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/error.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/fwd.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/manifest/mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/manifest_mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory_converter.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sardine.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sequenced.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/concepts.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/ring.hpp
)

target_compile_features(sardine PUBLIC cxx_std_23)

find_package(emu REQUIRED)

target_link_libraries(sardine PUBLIC
    emu::core
)

if (NOT SARDINE_BUILD_PYTHON_MODULE)

    # Only install the headers when building the C++ library.
    install(TARGETS sardine
        FILE_SET HEADERS
    )

else() # When building the python wheel

    # Pybind11 needs help locating the Python interpreter/development module
    # when driven from conan-py-build.
    set(PYBIND11_FINDPYTHON ON)
    # find_package(Python 3.10
    #     REQUIRED COMPONENTS Interpreter Development.Module
    #     OPTIONAL_COMPONENTS Development.SABIModule)
    find_package(pybind11 CONFIG REQUIRED)

    pybind11_add_module(_sardine
        src/python/_sardine.cpp
        src/python/dlpack.cpp
        src/python/context.cpp
        src/python/memory.cpp
        # src/python/mapping.cpp
        # src/python/buffer.cpp
        # src/python/package.cpp


        src/python/region/managed.cpp
        src/python/region/managed_tensor.cpp
        src/python/region/host.cpp

        src/python/sequenced.cpp

        src/python/utility/sync.cpp
    )

    # TODO: check if needed.
    set_target_properties(_sardine PROPERTIES POSITION_INDEPENDENT_CODE ON)

    target_include_directories(_sardine PUBLIC include)

    target_compile_features(_sardine PUBLIC cxx_std_23)

    target_link_libraries(_sardine PRIVATE sardine emu::python)

    # Install the python extension and the sardine shared library side by side
    # inside the wheel's `sardine/` package. conan-py-build handles RPATH
    # patching and bundling of the remaining runtime dependencies from
    # `.conan-libs/`.
    install(TARGETS _sardine LIBRARY DESTINATION sardine)
    install(TARGETS sardine LIBRARY DESTINATION sardine)

endif()



# add_executable(sardine_main src/main.cpp)

# target_link_libraries(sardine_main PUBLIC sardine)

########################################################################
#
# Test
#
include(CTest)
if (BUILD_TESTING)
    add_subdirectory(test/lib)
endif()
