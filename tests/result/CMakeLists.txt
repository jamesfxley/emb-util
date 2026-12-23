# SPDX-License-Identifier: MIT
house_cxx_add_module_test(emb_util result
    SOURCES callback_test.cpp result_test.cpp
)

# FR-1 and FR-6 as compile failures. See tests/CMakeLists.txt.
emb_util_refusal_probe(emb_util_result_probe emb_util::result)
emb_util_refusal(emb_util_refuses_discarded_result emb_util::result 1
    "nodiscard")
emb_util_refusal(emb_util_refuses_result_same_type emb_util::result 2
    "do not convert to each other")
emb_util_refusal(emb_util_refuses_result_convertible_types emb_util::result 3
    "do not convert to each other")
