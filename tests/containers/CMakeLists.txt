# SPDX-License-Identifier: MIT
# Threads::Threads supports the SPSC concurrency test.
house_cxx_add_module_test(emb_util containers
    SOURCES fixed_string_test.cpp flat_map_test.cpp ring_buffer_test.cpp
            ring_index_test.cpp
    LIBRARIES Threads::Threads
)

# The source option puts -O2 after -Og on the compile line, so it wins. The
# probe checks frames below 1 KiB for a 4 KiB value (BR-16).
add_library(emb_util_flat_map_stack_probe OBJECT flat_map_stack_probe.cpp)
target_link_libraries(emb_util_flat_map_stack_probe
    PRIVATE emb_util_strict emb_util::containers)
set_property(SOURCE flat_map_stack_probe.cpp APPEND PROPERTY
    COMPILE_OPTIONS -O2 -fstack-usage)
add_test(NAME emb_util_flat_map_stack
    COMMAND ${CMAKE_COMMAND}
            -DSU_DIR=${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/emb_util_flat_map_stack_probe.dir
            -DLIMIT=1024
            -P ${CMAKE_CURRENT_SOURCE_DIR}/flat_map_stack.cmake)

# Compile-failure probes cover discarded results (BR-7) and throwing values
# (BR-16).
emb_util_refusal_probe(emb_util_containers_probe emb_util::containers)
foreach(EMB_UTIL_PROBE_CASE
        "1;fixed_string_assign" "2;fixed_string_append"
        "3;flat_map_insert_or_assign" "4;flat_map_try_emplace"
        "5;ring_buffer_push" "6;ring_buffer_acquire")
    list(GET EMB_UTIL_PROBE_CASE 0 EMB_UTIL_PROBE_N)
    list(GET EMB_UTIL_PROBE_CASE 1 EMB_UTIL_PROBE_WHAT)
    house_cxx_add_refusal_test(
        emb_util_refuses_discarded_${EMB_UTIL_PROBE_WHAT} PACKAGE emb_util
        SOURCE refusal_probe.cpp DEFINITIONS PROBE=${EMB_UTIL_PROBE_N}
        LIBRARIES emb_util::containers EXPECT "nodiscard")
endforeach()
house_cxx_add_refusal_test(emb_util_refuses_flat_map_throwing_value
    PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=7
    LIBRARIES emb_util::containers EXPECT "constructor to be noexcept")
house_cxx_add_refusal_test(emb_util_refuses_ring_buffer_without_counter
    PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=8
    LIBRARIES emb_util::containers EXPECT "template argument")
