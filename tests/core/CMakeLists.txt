# SPDX-License-Identifier: MIT
# The test builds against the umbrella header alone, so it checks the public
# surface and not one header in isolation.
house_cxx_add_module_test(emb_util core
    SOURCES emb_util_test.cpp
)

# The host test compares header constants with the CMake version, not copied
# literals. Definitions on core would leak build-time values into consumers.
house_cxx_version_definitions(emb_util_core_tests emb_util PRIVATE)
