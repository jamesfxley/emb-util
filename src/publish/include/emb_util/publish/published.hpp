// SPDX-License-Identifier: MIT
#pragma once

/// \file published.hpp
/// Publication across two contexts (CR-1..CR-11) using 32-bit atomic words
/// (CR-5). A seqlock suits a reader that cannot preempt the writer. A slot ring
/// suits one that can. There is no default strategy (CR-1).

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "emb_util/publish/detail/published_words.hpp"
#include "emb_util/result/result.hpp"

namespace emb_util {

/// A slot-ring read succeeds or reports exhaustion (CR-3, CR-4).
enum class PublishedReadError : std::uint8_t {
    NONE = 0,   ///< The read succeeded.
    EXHAUSTED,  ///< No attempt was validated.
};

/// A stable short name, for a caller's log line. Never null (CR-11).
[[nodiscard]] constexpr const char* describe(
    PublishedReadError error) noexcept {
    switch (error) {
        case PublishedReadError::NONE:
            return "none";
        case PublishedReadError::EXHAUSTED:
            return "read attempts exhausted";
    }
    return "unknown";
}

/// Reader and writer contexts, with no default protocol (CR-1).
enum class PublishStrategy : std::uint8_t {
    /// An interrupt handler writes and mainline reads. The reader can spin.
    /// A reader that preempts its writer would spin for ever.
    SEQLOCK_WRITER_NOT_PREEMPTIBLE,

    /// Mainline writes. A reader in any context makes bounded read attempts.
    /// The sole writer stores rarely relative to the duration of a read.
    SLOT_RING_READER_MAY_PREEMPT,
};

/// A `T` published across contexts. A strategy must be named.
template <typename T, PublishStrategy Strategy>
class Published;

/// Seqlock publication for a writer the reader cannot preempt (CR-2).
template <typename T>
class Published<T, PublishStrategy::SEQLOCK_WRITER_NOT_PREEMPTIBLE> {
   public:
    // The trivial-copyability check must not depend on which members are
    // odr-used. A reader-only consumer never calls store(), and store() is
    // where check_publishable() runs.
    static_assert(std::is_trivially_copyable_v<T>,
                  "a published value is copied through memcpy");

    /// Publish `value` only from the writer, which its reader cannot preempt.
    void store(const T& value) noexcept {
        detail::check_publishable<T>();
        const std::uint32_t start = sequence_.load(std::memory_order_relaxed);
        // The odd count needs no release of its own: each word's release
        // store carries it to a reader that sees the word.
        sequence_.store(start + 1, std::memory_order_relaxed);
        detail::write_words(words_, value);
        // A reader that acquires the even count sees every word written.
        sequence_.store(start + 2, std::memory_order_release);
        published_.store(true, std::memory_order_release);
    }

    /// Return the latest whole value, or `T{}` before the first store (CR-8).
    /// Spinning terminates only because this reader cannot preempt the writer.
    [[nodiscard]] T load() const noexcept {
        for (;;) {
            // The flag precedes the snapshot: a first store between a
            // snapshot and a later flag read would return zeroed words (CR-8).
            const bool stored = published_.load(std::memory_order_acquire);
            const std::uint32_t before =
                sequence_.load(std::memory_order_acquire);
            const T value = detail::read_words<T>(words_);
            // A word from a later store makes that store's odd count visible
            // here, so the count differs from before.
            const std::uint32_t after =
                sequence_.load(std::memory_order_relaxed);
            if (before == after && (before & 1U) == 0U) {
                // Zeroed words need not equal T{}. The flag distinguishes the
                // initial state even after the counter wraps at 2^31 stores
                // (CR-8).
                return stored ? value : T{};
            }
        }
    }

    /// \return whether a value has been published. Never becomes false again
    ///         once true (CR-6).
    [[nodiscard]] bool published() const noexcept {
        return published_.load(std::memory_order_acquire);
    }

   private:
    static constexpr std::size_t WORDS = detail::PUBLISHED_WORD_COUNT<T>;

    std::array<std::atomic<std::uint32_t>, WORDS> words_{};
    /// Odd while store() is writing, even between writes.
    std::atomic<std::uint32_t> sequence_{0};
    std::atomic<bool> published_{false};
};

/// Slot-ring publication for a reader that can preempt the writer (CR-3).
template <typename T>
class Published<T, PublishStrategy::SLOT_RING_READER_MAY_PREEMPT> {
   public:
    // The assertion is at class scope for the reason given in the seqlock
    // specialisation.
    static_assert(std::is_trivially_copyable_v<T>,
                  "a published value is copied through memcpy");

    // SLOT_COUNT is a power of two so count % SLOT_COUNT advances to the next
    // slot even across uint32_t wrap.
    /// Number of ring slots (CR-10).
    static constexpr std::size_t SLOT_COUNT = 4;

    /// Read attempts before exhaustion is reported.
    static constexpr int MAX_READ_ATTEMPTS = 3;

    /// Publish `value` from the sole writer, in mainline only.
    void store(const T& value) noexcept {
        detail::check_publishable<T>();
        const std::uint32_t next = count_.load(std::memory_order_relaxed) + 1;
        // Each word's release store carries the previous store's count to a
        // reader that sees the word. The later count release only orders the
        // accesses before it, so without the per-word release another core
        // could validate overwritten words.
        detail::write_words(slots_[next % SLOT_COUNT], value);
        count_.store(next, std::memory_order_release);
        published_.store(true, std::memory_order_release);
    }

    /// Return a validated value, or EXHAUSTED after bounded attempts (CR-3).
    /// Before the first store, any reader succeeds with `T{}` (CR-8).
    [[nodiscard]] Result<T, PublishedReadError> load() const noexcept {
        for (int attempt = 0; attempt < MAX_READ_ATTEMPTS; ++attempt) {
            // Zeroed slots need not equal T{}. The flag survives counter wrap
            // at 2^32 stores. It is stored after count_, so true exposes a
            // written slot (CR-8).
            if (!published_.load(std::memory_order_acquire)) {
                return T{};
            }
            const std::uint32_t before = count_.load(std::memory_order_acquire);
            const T value = detail::read_words<T>(slots_[before % SLOT_COUNT]);

            // The word loads acquire, so a word from the store that reuses
            // this slot makes the count of the store before it visible here,
            // and after - before is then at least SLOT_COUNT - 1. The writer
            // reaches this slot after SLOT_COUNT - 1 stores, so equality is
            // too strict.
            const std::uint32_t after = count_.load(std::memory_order_relaxed);
            if (detail::slot_read_validates(before, after, SLOT_COUNT)) {
                return value;
            }
        }
        return PublishedReadError::EXHAUSTED;
    }

    /// \return whether a value has been published. Never becomes false again
    ///         once true (CR-6).
    [[nodiscard]] bool published() const noexcept {
        return published_.load(std::memory_order_acquire);
    }

   private:
    static constexpr std::size_t WORDS = detail::PUBLISHED_WORD_COUNT<T>;

    std::array<std::array<std::atomic<std::uint32_t>, WORDS>, SLOT_COUNT>
        slots_{};
    /// The completed-store count selects the live slot as count_ % SLOT_COUNT.
    std::atomic<std::uint32_t> count_{0};
    std::atomic<bool> published_{false};
};

}  // namespace emb_util
