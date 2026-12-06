// SPDX-License-Identifier: MIT
// The staged package supplies every header to a freestanding cross build. The
// unit is compiled and not linked or run.
#include <array>
#include <cstdint>
#include <span>

#include "pico_util/pico_util.hpp"

int cross_smoke() {
    std::array<std::uint8_t, 8> buffer{};
    pico_util::write_le<std::uint16_t>(std::span<std::uint8_t>{buffer}, 0xBEEF,
                                       4);
    pico_util::HeapWatermark watermark;
    watermark.arm();
    return buffer[4] == 0xEF ? 0 : 1;
}
