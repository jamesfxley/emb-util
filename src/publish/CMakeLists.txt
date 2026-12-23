# SPDX-License-Identifier: MIT
# Cross-context value publication (CR-1..CR-11).
add_library(emb_util_publish INTERFACE)
add_library(emb_util::publish ALIAS emb_util_publish)

target_sources(emb_util_publish INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/emb_util/publish/detail/published_words.hpp
        include/emb_util/publish/published.hpp
)

target_include_directories(emb_util_publish INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(emb_util_publish INTERFACE cxx_std_20)

# The slot ring reports an exhausted read through Result (CR-3), the only
# dependency between modules.
target_link_libraries(emb_util_publish INTERFACE emb_util::result)
