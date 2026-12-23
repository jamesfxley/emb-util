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

# house_cxx_strict_consumer comes from House's modules, which the consumer gate
# adds to CMAKE_MODULE_PATH. A configuration by hand passes
# -DCMAKE_MODULE_PATH=<checkout>/infra/cxx/cmake.
include(house_consumer)

# Only an out-of-tree consumer can detect missing installed headers.
# The merged compile database has no entry for this unit, so .lintignore
# must exclude it. The .cxx extension is still enumerated by the lint gate.
find_package(emb_util CONFIG REQUIRED)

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

# The source asserts that the installed headers carry the version of the package
# that was found.
target_compile_definitions(consumer_smoke PRIVATE
    EMB_UTIL_FOUND_VERSION_MAJOR=${emb_util_VERSION_MAJOR}
    EMB_UTIL_FOUND_VERSION_MINOR=${emb_util_VERSION_MINOR}
    EMB_UTIL_FOUND_VERSION_PATCH=${emb_util_VERSION_PATCH}
)

# Warnings fail here, in installed headers too, because .lintignore excludes
# these units from clang-tidy.
house_cxx_strict_consumer(consumer_smoke)
