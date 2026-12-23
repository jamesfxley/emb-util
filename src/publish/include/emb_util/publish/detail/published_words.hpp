// SPDX-License-Identifier: MIT
#pragma once

/// \file published_words.hpp
/// A published value as 32-bit atomic words (CR-5), and the check that a
/// slot-ring read is whole (CR-10).

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace emb_util::detail {

/// Number of 32-bit words a `T` occupies when published.
template <typename T>
inline constexpr std::size_t PUBLISHED_WORD_COUNT =
    (sizeof(T) + sizeof(std::uint32_t) - 1) / sizeof(std::uint32_t);

/// Copy `value` into `words`, each word with a release store. A reader whose
/// acquire load returns a word from this call then sees every write that
/// preceded it in the writer, including the counter write that lets the reader
/// reject the word: the odd sequence count, or the previous store's ring count.
/// \param words destination, whose length covers `sizeof(T)`.
/// \param value the value to publish.
template <typename T, std::size_t N>
void write_words(std::array<std::atomic<std::uint32_t>, N>& words,
                 const T& value) noexcept {
    std::array<std::uint32_t, N> raw{};
    std::memcpy(raw.data(), &value, sizeof(T));
    for (std::size_t i = 0; i < N; ++i) {
        words[i].store(raw[i], std::memory_order_release);
    }
}

/// Reassemble a `T`, each word with an acquire load, so the caller's re-read
/// of its counter cannot take a value older than the writes that preceded any
/// word returned. The caller's protocol validates the value.
/// \param words source, whose length covers `sizeof(T)`.
template <typename T, std::size_t N>
[[nodiscard]] T read_words(
    const std::array<std::atomic<std::uint32_t>, N>& words) noexcept {
    std::array<std::uint32_t, N> raw{};
    for (std::size_t i = 0; i < N; ++i) {
        raw[i] = words[i].load(std::memory_order_acquire);
    }
    T value{};
    // The void* cast silences GCC's -Wclass-memaccess for a trivially copyable
    // T that is not trivial, such as one with a default member initialiser
    // (CR-8).
    std::memcpy(static_cast<void*>(&value), raw.data(), sizeof(T));
    return value;
}

/// Whether the writer left the slot chosen at `before` intact (CR-10).
/// `after` is the counter re-read after the words. `slots` is the ring size.
[[nodiscard]] constexpr bool slot_read_validates(std::uint32_t before,
                                                 std::uint32_t after,
                                                 std::size_t slots) noexcept {
    // The difference is taken in 32 bits, where the counter wraps, and is
    // widened only for the comparison.
    const std::uint32_t advanced = after - before;
    return advanced < slots - 1U;
}

/// Requirements for trivial copying (CR-7) and lock-free word access.
template <typename T>
constexpr void check_publishable() noexcept {
    static_assert(std::is_trivially_copyable_v<T>,
                  "a published value is copied through memcpy");
    // There is no alignment constraint, because the value is assembled in an
    // aligned local and copied with memcpy.
#if defined(__ARM_ARCH_6M__)
    // Cortex-M0+ (RP2040). is_always_lock_free covers compare_exchange, which
    // ARMv6-M cannot do natively. Asserting it would reject this target, whose
    // word loads and stores are lock-free: GCC emits ldr then dmb for an
    // acquire load and dmb then str for a release store, with no libcall or
    // lock. The size check excludes a lock beside the value (CR-5).
    static_assert(sizeof(std::atomic<std::uint32_t>) == sizeof(std::uint32_t),
                  "a 32-bit atomic must be no wider than the value it holds");
#else
    // Cortex-M33 (RP2350) and the host, where is_always_lock_free holds.
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free,
                  "publication is only lock-free if a 32-bit atomic is");
#endif
}

}  // namespace emb_util::detail
