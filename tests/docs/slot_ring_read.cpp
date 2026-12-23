// SPDX-License-Identifier: MIT
// The bounded slot-ring read from the usage guide.
#include <cstdint>

#include "emb_util/emb_util.hpp"
#include "emb_util/publish/published.hpp"

namespace doc_examples {
void use(std::int64_t offset);

emb_util::PublishedReadError slot_ring_read(
    const emb_util::Published<
        std::int64_t, emb_util::PublishStrategy::SLOT_RING_READER_MAY_PREEMPT>&
        clock) {
#include "slot_ring_read.inc"
    return emb_util::PublishedReadError::NONE;
}
}  // namespace doc_examples
