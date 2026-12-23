# SPDX-License-Identifier: MIT
# Tests are added after src/ so their module targets already exist. Keeping
# tests outside src/ means rules over shipped sources need no test exclusions.

# Two real threads exercise the SPSC handoff.
find_package(Threads REQUIRED)

# Each probe source builds normally here, so that it is known to be sound. A
# refusal test builds it again with PROBE defined, which selects one statement
# that must fail to compile for the reason EXPECT names. Strict flags turn a
# discarded nodiscard result into an error.
function(emb_util_refusal_probe NAME MODULE)
    add_library(${NAME} OBJECT refusal_probe.cpp)
    target_link_libraries(${NAME} PRIVATE emb_util_strict ${MODULE})
endfunction()

add_subdirectory(bytes)
add_subdirectory(containers)
add_subdirectory(core)
add_subdirectory(heap)
add_subdirectory(publish)
add_subdirectory(result)
add_subdirectory(testing)

# The examples in the documents, compiled from the documents.
add_subdirectory(docs)
