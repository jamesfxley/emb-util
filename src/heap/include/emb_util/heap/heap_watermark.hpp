// SPDX-License-Identifier: MIT
#pragma once

/// \file heap_watermark.hpp
/// Observe net heap growth since a baseline (MR-1), using uordblks (MR-2).
/// An allocation and free that net to zero are invisible to this proxy (MR-1).

#include <cstddef>

#include "emb_util/heap/detail/libc_heap.hpp"

namespace emb_util {

/// Net C-heap growth since an explicitly captured baseline (MR-1).
class HeapWatermark {
   public:
    /// Bytes in use via mallinfo2, mallinfo, or 0 if neither exists (MR-2).
    /// This is a single-threaded diagnostic. mallinfo is not thread safe.
    [[nodiscard]] static std::size_t in_use_bytes() noexcept {
        return detail::libc_bytes_in_use();
    }

    /// Capture the current heap usage as the baseline. Call it once
    /// initialisation is done. A later call replaces the baseline (MR-3).
    void arm() noexcept {
        baseline_ = in_use_bytes();
        armed_ = true;
    }

    /// Whether a baseline exists, so that "no baseline" is distinguishable
    /// from "nothing grew" (MR-8).
    [[nodiscard]] bool armed() const noexcept { return armed_; }

    /// Whether this build can measure net heap growth (MR-8, MR-2, MR-1).
    [[nodiscard]] static constexpr bool measuring() noexcept {
        return detail::HEAP_READABLE;
    }

    /// Heap growth since arm(), clamped at 0, so a net shrink reads as 0. The
    /// value is 0 before arm().
    [[nodiscard]] std::size_t growth_bytes() const noexcept {
        if (!armed_) {
            return 0;
        }
        const std::size_t used = in_use_bytes();
        return used > baseline_ ? used - baseline_ : 0;
    }

   private:
    std::size_t baseline_ = 0;
    bool armed_ = false;
};

}  // namespace emb_util
