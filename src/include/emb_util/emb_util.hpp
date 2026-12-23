// SPDX-License-Identifier: MIT
#pragma once

/// \file emb_util.hpp
/// Header-only shared utilities for host tests and firmware (AR-1, AR-2).
/// It leaves out the allocation harness, whose headers belong in test programs.

// IWYU pragma: begin_exports
#include "emb_util/bytes/as_bytes.hpp"
#include "emb_util/bytes/byte_order.hpp"
#include "emb_util/containers/fixed_string.hpp"
#include "emb_util/containers/flat_map.hpp"
#include "emb_util/containers/ring_buffer.hpp"
#include "emb_util/containers/ring_index.hpp"
#include "emb_util/heap/heap_watermark.hpp"
#include "emb_util/publish/published.hpp"
#include "emb_util/result/callback.hpp"
#include "emb_util/result/result.hpp"

// IWYU pragma: end_exports

namespace emb_util {

/// \name Library version
/// These mirror project(emb_util VERSION ...). A host test catches drift.
/// \{

/// Major version component.
inline constexpr int VERSION_MAJOR = 0;
/// Minor version component.
inline constexpr int VERSION_MINOR = 2;
/// Patch version component.
inline constexpr int VERSION_PATCH = 0;

/// \}

}  // namespace emb_util
