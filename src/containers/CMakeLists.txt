# SPDX-License-Identifier: MIT
# Fixed-capacity containers (BR-1..BR-16, and CR-9 for the SPSC counter).
add_library(emb_util_containers INTERFACE)
add_library(emb_util::containers ALIAS emb_util_containers)

target_sources(emb_util_containers INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/emb_util/containers/fixed_string.hpp
        include/emb_util/containers/flat_map.hpp
        include/emb_util/containers/ring_buffer.hpp
        include/emb_util/containers/ring_index.hpp
)

target_include_directories(emb_util_containers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_containers INTERFACE cxx_std_20)
