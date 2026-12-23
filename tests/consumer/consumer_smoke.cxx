// SPDX-License-Identifier: MIT
// The installed package supplies every header through find_package (AR-3).
// No source-tree paths can hide a missing installed header.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

#include "emb_util/emb_util.hpp"
#include "emb_util/testing/allocation_counter.hpp"

// This header is not reached through the umbrella, by design (MR-5). This is
// the one translation unit of the executable, as the header requires.
#include "emb_util/testing/allocation_operators.ipp"

// The installed headers and the package version agree.
static_assert(emb_util::VERSION_MAJOR == EMB_UTIL_FOUND_VERSION_MAJOR &&
              emb_util::VERSION_MINOR == EMB_UTIL_FOUND_VERSION_MINOR &&
              emb_util::VERSION_PATCH == EMB_UTIL_FOUND_VERSION_PATCH);

// The consumer supplies its own error taxonomy.
enum class SmokeError : unsigned char { NONE = 0, FAILED };

int main() {
    // The umbrella must carry the version constants and reach HeapWatermark.
    std::printf("emb_util %d.%d.%d\n", emb_util::VERSION_MAJOR,
                emb_util::VERSION_MINOR, emb_util::VERSION_PATCH);

    emb_util::HeapWatermark watermark;
    if (watermark.armed() || watermark.growth_bytes() != 0U) {
        return 1;
    }

    watermark.arm();
    if (!watermark.armed()) {
        return 1;
    }

    // The bytes module arrives through the umbrella too and is usable from a
    // consumer's own translation unit (DR-1..DR-5).
    std::array<std::uint8_t, 4> field{};
    emb_util::write_be_at<0, std::uint32_t>(std::span<std::uint8_t, 4>{field},
                                            0xCAFEF00D);
    if (emb_util::read_be<std::uint32_t>(
            std::span<const std::uint8_t>{field}) != 0xCAFEF00DU) {
        return 1;
    }
    if (emb_util::as_bytes("pico").size() != 4U) {
        return 1;
    }

    // The result module arrives through the umbrella too (FR-1..FR-11).
    const emb_util::Result<int, SmokeError> good = 11;
    const emb_util::Result<int, SmokeError> bad = SmokeError::FAILED;
    if (!good.ok() || good.value() != 11 || bad.ok() ||
        bad.value_or(-1) != -1) {
        return 1;
    }
    const emb_util::Callback<void(int)> unbound;
    unbound(4);
    if (static_cast<bool>(unbound)) {
        return 1;
    }

    // The containers module arrives through the umbrella too (BR-1..BR-16).
    auto label = emb_util::FixedString<16>::truncated("pico");
    emb_util::FlatMap<int, int, 4> table;
    if (table.insert_or_assign(1, 10) == nullptr) {
        return 1;
    }
    emb_util::RingBuffer<int, 4, emb_util::SingleContextCounter> ring;
    if (!ring.push(5)) {
        return 1;
    }
    if (label.view() != "pico" || table.value_or(1, -1) != 10 ||
        ring.size() != 1U) {
        return 1;
    }
    // The umbrella also reaches the ring arithmetic used by pico-http.
    const emb_util::RingPosition next = emb_util::ring_index<4>(
        emb_util::RingPosition{3}, emb_util::RingCount{2});
    if (next.index != 1U ||
        emb_util::ring_run<4>(emb_util::RingPosition{3}, emb_util::RingCount{2})
                .elements != 1U) {
        return 1;
    }

    // The publish module arrives through the umbrella too (CR-1..CR-10).
    emb_util::Published<
        std::uint64_t,
        emb_util::PublishStrategy::SEQLOCK_WRITER_NOT_PREEMPTIBLE>
        edge;
    if (edge.published()) {
        return 1;
    }
    edge.store(0x0123456789ABCDEF);
    if (!edge.published() || edge.load() != 0x0123456789ABCDEFU) {
        return 1;
    }

    // Sibling test trees consume the installed harness (MR-5, MR-6).
    {
        const emb_util::testing::AllocationGuard counted;
        const std::vector<char> probe(256, 'y');
        if (emb_util::testing::AllocationGuard::count() == 0U) {
            return 1;
        }
    }

    // HeapWatermark also works in a consumer's translation unit (MR-1).
    const std::vector<char> block(std::size_t{64} * 1024, 'x');
    std::printf("growth=%zu in_use=%zu\n", watermark.growth_bytes(),
                emb_util::HeapWatermark::in_use_bytes());
    return 0;
}
