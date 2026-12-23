# SPDX-License-Identifier: MIT
house_cxx_add_module_test(emb_util heap
    SOURCES heap_watermark_test.cpp
)

# A framework-free executable observes an empty heap (MR-8).
# Explicit --as-needed avoids loading the unused C++ runtime's exception pool
# before main(), independently of the toolchain's default.
add_executable(emb_util_heap_fresh fresh_heap_measuring.cpp)
target_link_libraries(emb_util_heap_fresh PRIVATE emb_util_strict emb_util::heap)
target_link_options(emb_util_heap_fresh PRIVATE LINKER:--as-needed)
add_test(NAME emb_util_heap_fresh_measuring COMMAND emb_util_heap_fresh)
