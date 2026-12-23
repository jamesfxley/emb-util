# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.26)

project(emb_util_consumer_smoke LANGUAGES CXX)

# A host consumer runs. A cross consumer has no runtime to link against, so it
# is compiled and not linked, and nothing runs it.
if(CMAKE_CROSSCOMPILING)
    set(EMB_UTIL_CONSUMER_SOURCE cross_smoke.cxx)
else()
    set(EMB_UTIL_CONSUMER_SOURCE consumer_smoke.cxx)
endif()

# Only an out-of-tree consumer can detect missing installed headers.
# The merged compile database has no entry for this unit, so .lintignore
# must exclude it. The .cxx extension is still enumerated by the lint gate.
set(EMB_UTIL_CONSUMER_VERSION "" CACHE STRING "Requested package version")
find_package(emb_util ${EMB_UTIL_CONSUMER_VERSION} REQUIRED)

if(CMAKE_CROSSCOMPILING)
    add_library(consumer_smoke OBJECT ${EMB_UTIL_CONSUMER_SOURCE})
else()
    add_executable(consumer_smoke ${EMB_UTIL_CONSUMER_SOURCE})
endif()

# Naming every module detects exports that the umbrella could hide transitively.
target_link_libraries(consumer_smoke PRIVATE
    emb_util::core
    emb_util::containers
    emb_util::bytes
    emb_util::heap
    emb_util::publish
    emb_util::result
    emb_util::testing
)

target_compile_features(consumer_smoke PRIVATE cxx_std_20)

# Warnings fail here because .lintignore excludes these units from clang-tidy.
# House's CMake helpers, such as house_cxx_add_strict_target(), are unavailable
# in this standalone installed-package consumer, so strict options are stated
# directly.
set(EMB_UTIL_CONSUMER_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wold-style-cast
    -Wformat=2
    -Werror
)
set_source_files_properties(${EMB_UTIL_CONSUMER_SOURCE} PROPERTIES
    COMPILE_OPTIONS "${EMB_UTIL_CONSUMER_WARNINGS}")
