# SPDX-License-Identifier: MIT
# Two threads exercise publication under concurrency.
house_cxx_add_module_test(emb_util publish
    SOURCES published_test.cpp
    LIBRARIES Threads::Threads
)

# The counter-wrap test runs on one thread, so ThreadSanitizer can find nothing
# in it, and under ThreadSanitizer its 2^31 + 2^32 stores take minutes rather
# than seconds. The default and address builds still run it (CR-2, CR-3, CR-8).
if(NOT EMB_UTIL_SANITIZE STREQUAL "thread")
    # The source option puts -O2 after -Og on the compile line, so it wins.
    # This keeps the stores practical in every other build type.
    house_cxx_add_module_test(emb_util publish
        SOURCES published_wrap_test.cpp
        NAME emb_util_publish_wrap_tests
    )
    set_property(SOURCE published_wrap_test.cpp APPEND
        PROPERTY COMPILE_OPTIONS -O2)
endif()

# Compile-failure probes check the strategy and payload type (CR-1, CR-7).
emb_util_refusal_probe(emb_util_publish_probe emb_util::publish)
house_cxx_add_refusal_test(emb_util_refuses_published_without_strategy
    PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=1
    LIBRARIES emb_util::publish EXPECT "template argument")
house_cxx_add_refusal_test(emb_util_refuses_published_non_trivial_payload
    PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=2
    LIBRARIES emb_util::publish EXPECT "copied through memcpy")
