// SPDX-License-Identifier: MIT
#pragma once

/// \file libc_heap.hpp
/// The C library's own account of its heap, read through mallinfo (MR-2).

#include <cstddef>
// newlib declares the malloc family with _NOTHROW in <stdlib.h> and without it
// in <malloc.h>. Clang models that attribute as an exception specification and
// rejects the later declaration that adds one, so <stdlib.h> must come first.
// The include stays in this block because beside <malloc.h> the include sort
// would put the C header above <cstdlib> and restore the failing order.
#include <cstdlib>

#if defined(__has_include)
// glibc's version macros are read below. <cstdlib> already includes glibc's
// <features.h>. Including it here names the source of the macros, and the guard
// keeps an unrelated features.h of a consumer out on any other libc.
#if defined(__GLIBC__)
#include <features.h>
#endif
// A libc can ship <malloc.h> without mallinfo, so the header alone proves
// nothing. Only glibc and newlib, whose manuals document these functions in
// <malloc.h>, take a mallinfo arm; <cstdlib> has defined their macros by here.
#if __has_include(<malloc.h>) && (defined(__GLIBC__) || defined(__NEWLIB__))
#include <malloc.h>
// glibc 2.33 added mallinfo2 and deprecated mallinfo. newlib provides only
// mallinfo.
// EMB_UTIL_HAVE_MALLINFO and EMB_UTIL_HAVE_MALLINFO2 are feature-detection
// flags and must be testable by #if, which a constexpr constant cannot be.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define EMB_UTIL_HAVE_MALLINFO 1
#if defined(__GLIBC__) && \
    (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 33))
// A feature-detection flag, for the reason given above.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define EMB_UTIL_HAVE_MALLINFO2 1
#endif
#endif
#endif

namespace emb_util::detail {

/// Whether this build can read its allocator through mallinfo (MR-2). Under
/// AddressSanitizer or ThreadSanitizer, allocations bypass the glibc arena that
/// mallinfo reads, so it reads 0.
inline constexpr bool HEAP_READABLE =
#if !(defined(EMB_UTIL_HAVE_MALLINFO2) || defined(EMB_UTIL_HAVE_MALLINFO))
    false;
#elif defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
    false;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
    false;
#else
    true;
#endif
#else
    true;
#endif

/// Bytes in use via mallinfo2, mallinfo, or 0 if neither exists (MR-2).
/// mallinfo is not thread safe, so the caller reads from one thread.
[[nodiscard]] inline std::size_t libc_bytes_in_use() noexcept {
#if defined(EMB_UTIL_HAVE_MALLINFO2)
    // The caller's contract is single-threaded use, stated in the doc
    // comment.
    // NOLINTNEXTLINE(concurrency-mt-unsafe)
    const struct mallinfo2 info = mallinfo2();
    return static_cast<std::size_t>(info.uordblks);
#elif defined(EMB_UTIL_HAVE_MALLINFO)
    // The single-threaded contract is the same as for mallinfo2 above.
    // NOLINTNEXTLINE(concurrency-mt-unsafe)
    const struct mallinfo info = mallinfo();
    return static_cast<std::size_t>(info.uordblks);
#else
    return 0;
#endif
}

}  // namespace emb_util::detail
