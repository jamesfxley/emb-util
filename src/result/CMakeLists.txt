# SPDX-License-Identifier: MIT
# Fallible returns and non-owning callbacks (FR-1..FR-11).
add_library(emb_util_result INTERFACE)
add_library(emb_util::result ALIAS emb_util_result)

target_sources(emb_util_result INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/emb_util/result/callback.hpp
        include/emb_util/result/result.hpp
)

target_include_directories(emb_util_result INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_result INTERFACE cxx_std_20)
