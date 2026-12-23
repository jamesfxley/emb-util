# SPDX-License-Identifier: MIT
set(EMB_UTIL_PUBLIC_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_subdirectory(bytes)
add_subdirectory(containers)
add_subdirectory(heap)
add_subdirectory(publish)
add_subdirectory(result)
add_subdirectory(testing)

# Version definitions belong on the host test: INTERFACE definitions here
# would propagate build-time values into installed consumers.
add_library(emb_util_core INTERFACE)
add_library(emb_util::core ALIAS emb_util_core)

target_sources(emb_util_core INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${EMB_UTIL_PUBLIC_INCLUDE_DIR}
    FILES
        ${EMB_UTIL_PUBLIC_INCLUDE_DIR}/emb_util/emb_util.hpp
)

target_include_directories(emb_util_core INTERFACE
    $<BUILD_INTERFACE:${EMB_UTIL_PUBLIC_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_core INTERFACE cxx_std_20)

target_link_libraries(emb_util_core INTERFACE
    emb_util::bytes
    emb_util::containers
    emb_util::heap
    emb_util::publish
    emb_util::result
)
