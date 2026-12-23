# SPDX-License-Identifier: MIT
# The freestanding probe checks linking (AR-2) and supplies the footprint image
# (AR-4).
house_cxx_add_cross_probe(emb_util_header_probe PACKAGE emb_util
    SOURCE header_probe.cpp
    LIBRARIES emb_util::core
)

# The umbrella excludes the harness, so this probe checks it separately (AR-2).
house_cxx_add_cross_probe(emb_util_testing_probe PACKAGE emb_util
    SOURCE testing_probe.cpp
    LIBRARIES emb_util::testing
)

# The usage examples marked for firmware compile here, against the strict
# target, because they use freestanding code. tests/docs builds the rest.
house_cxx_add_doc_examples(emb_util_firmware_doc_examples PACKAGE emb_util
    GROUP firmware GROUPS firmware
    DOCUMENTS ${PROJECT_SOURCE_DIR}/docs/usage-guide.md
    HARNESS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/docs
    LIBRARIES emb_util::core)
