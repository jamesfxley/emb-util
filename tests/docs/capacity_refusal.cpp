// SPDX-License-Identifier: MIT
// The three ways to handle a full container, over the names the guide uses.
#include <string_view>

#include "emb_util/containers/ring_buffer.hpp"
#include "emb_util/emb_util.hpp"

namespace doc_examples {
void capacity_refusal(
    std::string_view value,
    emb_util::RingBuffer<int, 4, emb_util::SingleContextCounter>& ring,
    int sample) {
#include "capacity_refusal.inc"
    static_cast<void>(label);
}
}  // namespace doc_examples
