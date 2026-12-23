# SPDX-License-Identifier: MIT
# Wire-format byte access in both byte orders, over fixed-extent and
# dynamic-extent spans (DR-1..DR-5).
add_library(emb_util_bytes INTERFACE)
add_library(emb_util::bytes ALIAS emb_util_bytes)

target_sources(emb_util_bytes INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/emb_util/bytes/as_bytes.hpp
        include/emb_util/bytes/byte_order.hpp
)

target_include_directories(emb_util_bytes INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_bytes INTERFACE cxx_std_20)
