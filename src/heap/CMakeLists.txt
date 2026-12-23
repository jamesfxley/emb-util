# SPDX-License-Identifier: MIT
# Heap-growth observation after initialisation (MR-1..MR-4, MR-8).
add_library(emb_util_heap INTERFACE)
add_library(emb_util::heap ALIAS emb_util_heap)

target_sources(emb_util_heap INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/emb_util/heap/detail/libc_heap.hpp
        include/emb_util/heap/heap_watermark.hpp
)

target_include_directories(emb_util_heap INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_heap INTERFACE cxx_std_20)
