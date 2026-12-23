# SPDX-License-Identifier: MIT
house_cxx_add_module_test(emb_util result
    SOURCES callback_test.cpp result_test.cpp
)

# FR-1 and FR-6 as compile failures. See tests/CMakeLists.txt.
emb_util_refusal_probe(emb_util_result_probe emb_util::result)
house_cxx_add_refusal_test(emb_util_refuses_discarded_result PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=1
    LIBRARIES emb_util::result EXPECT "nodiscard")
house_cxx_add_refusal_test(emb_util_refuses_result_same_type PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=2
    LIBRARIES emb_util::result EXPECT "do not convert to each other")
house_cxx_add_refusal_test(emb_util_refuses_result_convertible_types
    PACKAGE emb_util
    SOURCE refusal_probe.cpp DEFINITIONS PROBE=3
    LIBRARIES emb_util::result EXPECT "do not convert to each other")
