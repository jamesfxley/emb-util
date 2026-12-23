# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.26)

include(cmake/house_bootstrap.cmake)

project(emb_util VERSION 0.2.0 LANGUAGES CXX)

# A cross build is freestanding: the helpers read CMAKE_CROSSCOMPILING.
house_cxx_common_settings(${CMAKE_CROSSCOMPILING})

# Every compiled source is owned, so -Werror applies to all of them.
# FREESTANDING follows the helper's CMAKE_CROSSCOMPILING default.
house_cxx_add_strict_target(emb_util_strict)

# Sanitisers apply before all targets, including GoogleTest: ASan's
# container-overflow detector needs both sides of a std::string boundary.
house_cxx_enable_sanitizers(EMB_UTIL)

# Options are declared before subdirectories read them. An undeclared option
# would read as an empty string.
house_cxx_declare_tests_option(EMB_UTIL)

# The probe forces the linker to resolve the umbrella on a freestanding
# target (AR-2). Nothing runs it.
# It is independent of GoogleTest and EMB_UTIL_ENABLE_TESTS, which is off in
# cross builds. It defaults on only for a top-level cross build.
set(EMB_UTIL_PROBE_DEFAULT OFF)
if(PROJECT_IS_TOP_LEVEL AND CMAKE_CROSSCOMPILING)
    set(EMB_UTIL_PROBE_DEFAULT ON)
endif()
option(EMB_UTIL_ENABLE_FIRMWARE_PROBE
    "Build the cross-compiled probe image" ${EMB_UTIL_PROBE_DEFAULT})

# Installation defaults on only when this is the top-level project. A parent
# owns subproject exports and can enable this option before adding the project.
house_cxx_declare_install_option(EMB_UTIL)

add_subdirectory(src)

if(EMB_UTIL_ENABLE_TESTS)
    house_cxx_enable_gtest()
    add_subdirectory(tests)
endif()

if(EMB_UTIL_ENABLE_FIRMWARE_PROBE)
    add_subdirectory(tests/firmware)
endif()

if(EMB_UTIL_ENABLE_INSTALL)
    # install(EXPORT) needs every target named in an exported link interface,
    # including emb_util_strict. Consumers never link it directly, and its
    # warning flags are not part of the shipped interface.
    house_cxx_install_package(
        PACKAGE emb_util VERSION ${PROJECT_VERSION}
        NAMESPACE emb_util
        TARGETS
            emb_util_strict
            emb_util_bytes
            emb_util_containers
            emb_util_core
            emb_util_heap
            emb_util_publish
            emb_util_result
            emb_util_testing
    )
endif()
