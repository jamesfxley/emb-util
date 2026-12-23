// SPDX-License-Identifier: MIT
// The staged package supplies every header to a freestanding cross build. The
// unit is compiled and not linked or run.
#include <array>
#include <cstdint>
#include <span>

#include "emb_util/emb_util.hpp"

// The installed headers and the package version agree.
static_assert(emb_util::VERSION_MAJOR == EMB_UTIL_FOUND_VERSION_MAJOR &&
              emb_util::VERSION_MINOR == EMB_UTIL_FOUND_VERSION_MINOR &&
              emb_util::VERSION_PATCH == EMB_UTIL_FOUND_VERSION_PATCH);

int cross_smoke() {
    std::array<std::uint8_t, 8> buffer{};
    emb_util::write_le<std::uint16_t>(std::span<std::uint8_t>{buffer}, 0xBEEF,
                                      4);
    emb_util::HeapWatermark watermark;
    watermark.arm();
    return buffer[4] == 0xEF ? 0 : 1;
}
