cmake_minimum_required(VERSION 3.27)

project(sardine VERSION 0.1.0 LANGUAGES CXX)

option(CONAN_ARGS "Additional conan args" "")

# Always generates compile_commands.json. Used by clangd and other tools.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Only when building the python module
if(SKBUILD)
    set(CONAN_INSTALL_ARGS "--build=missing;--options=sardine/*:python_module=True;")
    if (CONAN_ARGS)
        set(CONAN_INSTALL_ARGS "${CONAN_INSTALL_ARGS};${CONAN_ARGS}")
    endif()
    # We install all the libs next to each other in the sardine package.
    # Let them simply link together when installed.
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
        src/lib/buffer/factory.cpp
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
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sardine.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/cast/json.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/managed_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/type_mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/manifest_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/python/sardine_helper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/host/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed/manager.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/host.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/managed.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/region/cache.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/sync.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/barrier.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility/sync/spin_lock.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/config.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/native.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/base.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/factory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/package.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/utility.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/ring.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/buffer/request.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/dlpack.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/json_fwd.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type/json.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/concepts.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sequenced.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sequenced/factory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sequenced/package.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/logger.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/default_mapping.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/mapping_descriptor/type_mapper.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/pointer.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/package.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/interface.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory/factory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/sardine.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/type.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/error.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/claim_info.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/context_base.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory_converter.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/memory.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/sardine/utility.hpp
)

target_compile_features(sardine PUBLIC cxx_std_20)

find_package(emu REQUIRED)

target_link_libraries(sardine PUBLIC
    emu::core
)

if (NOT SKBUILD)

    # Only install the headers when building the C++ library.
    install(TARGETS sardine
        FILE_SET HEADERS
    )

else() # When building with scikit-build

    # in this configuration, pybind11 can't find the python interpreter by itself.
    find_package(Python 3.8
        REQUIRED COMPONENTS Interpreter Development.Module
        OPTIONAL_COMPONENTS Development.SABIModule)
    find_package(pybind11 CONFIG REQUIRED)

    pybind11_add_module(_sardine
        src/python/_sardine.cpp
        # src/python/dlpack.cpp
        # src/python/context.cpp
        # src/python/mapping.cpp
        # src/python/buffer.cpp
        # src/python/package.cpp

        # src/python/managed.cpp

        # src/python/region/host.cpp

        src/python/utility/sync.cpp
    )

    set_target_properties(_sardine PROPERTIES POSITION_INDEPENDENT_CODE ON)

    target_include_directories(_sardine PUBLIC include)

    target_compile_features(_sardine PUBLIC cxx_std_20)

    target_link_libraries(_sardine PRIVATE sardine emu::python)

    # Install the python module in the sardine python package.
    install(TARGETS _sardine LIBRARY DESTINATION sardine)

    # We also copy every shared libraries to the destination
    install(TARGETS sardine DESTINATION sardine)
    file(GLOB SHARED_LIBS "${CMAKE_BINARY_DIR}/[!_]*.so*")
    install(FILES ${SHARED_LIBS} DESTINATION sardine)

endif()



# add_executable(sardine_main src/main.cpp)

# target_link_libraries(sardine_main PUBLIC sardine)

########################################################################
#
# Test
#
include(CTest)
if (BUILD_TESTING)
    add_subdirectory(test)
endif()
