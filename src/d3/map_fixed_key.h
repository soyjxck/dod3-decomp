/*
 * A TMap<pointer, word> lookup the render thread makes for a fixed key, as the original compiles it: 16-byte pairs
 * { key, value, next, - } at the map's 0, hash heads at 0x34 (inline at 0x30 when that is 0), hash size at 0x38, and
 * the key's hash its own bits. The value's address, or 0 when the key is missing: the callers then read the word at
 * guest address 0, as the original does.
 */
#pragma once
#include "cpu/decomp.h"

namespace mapkey {
template <class M> inline uint32_t value_at(uint32_t map, uint32_t key)
{
    const uint32_t pairs = M::r32(map), size = M::r32(map + 0x38);
    if (!size) return 0;
    uint32_t heads = M::r32(map + 0x34);
    if (!heads) heads = map + 0x30;
    for (uint32_t i = M::r32(heads + ((key & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = pairs + (i << 4);
        if (M::r32(e) == key) {
            const uint64_t at = (uint64_t)pairs + ((uint64_t)i << 4);
            return (uint32_t)at ? (uint32_t)(at + 4) : 0;
        }
        i = M::r32(e + 8);
    }
    return 0;
}
}  // namespace mapkey
