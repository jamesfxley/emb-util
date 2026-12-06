// SPDX-License-Identifier: MIT
// Compile-failure probes (BR-5, BR-7, BR-16). With PROBE undefined the file
// builds normally. Each PROBE value enables one rejected statement.
#include "emb_util/containers/fixed_string.hpp"
#include "emb_util/containers/flat_map.hpp"
#include "emb_util/containers/ring_buffer.hpp"

namespace {

// A default constructor that is not noexcept.
struct MayThrow {
    MayThrow() noexcept(false) = default;
    int value = 0;
};

using Ring = emb_util::RingBuffer<int, 4, emb_util::SingleContextCounter>;

[[maybe_unused]] void containers_probe() {
#if defined(PROBE) && PROBE == 1
    emb_util::FixedString<8> text;
    text.assign("abc");  // BR-7
#elif defined(PROBE) && PROBE == 2
    emb_util::FixedString<8> text;
    text.append("abc");  // BR-7
#elif defined(PROBE) && PROBE == 3
    emb_util::FlatMap<int, int, 4> map;
    map.insert_or_assign(1, 1);  // BR-7
#elif defined(PROBE) && PROBE == 4
    emb_util::FlatMap<int, int, 4> map;
    map.try_emplace(1);  // BR-7
#elif defined(PROBE) && PROBE == 5
    Ring ring;
    ring.push(1);  // BR-7
#elif defined(PROBE) && PROBE == 6
    Ring ring;
    ring.acquire();  // BR-7
#elif defined(PROBE) && PROBE == 7
    // A value whose default constructor can throw, once the map is used
    // (BR-16).
    emb_util::FlatMap<int, MayThrow, 4> throwing;
    (void)throwing.try_emplace(1);
#elif defined(PROBE) && PROBE == 8
    // Counter has no default, so a ring that names none does not compile
    // (BR-5).
    emb_util::RingBuffer<int, 4> unnamed;
#else
    // The same statements with their results received. These must compile.
    emb_util::FixedString<8> text;
    (void)text.assign("abc");
    (void)text.append("abc");
    emb_util::FlatMap<int, int, 4> map;
    (void)map.insert_or_assign(1, 1);
    (void)map.try_emplace(2);
    Ring ring;
    (void)ring.push(1);
    (void)ring.acquire();
#endif
}

}  // namespace
