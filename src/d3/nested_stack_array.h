/*
 * The copy constructor of a TArray of TArrays of 12-byte elements, both on the memory stack, as the game inlines it
 * (01047ADC, 01047694): dst = { 0, 0, 0 }; unless dst is src, max = the source count and the block pushed on the
 * stack (d3/mem_stack.h); each inner array is built the same way, in place (skipped when its address is 0), its
 * elements copied word for word. Counts are read again where the original reads them again, and the count last read
 * is the one stored. The source's outer array: data at `data_at` (or inline at the source itself when that is 0 and
 * `inline_data`), count at `count_at`.
 */
#pragma once
#include "d3/mem_stack.h"

namespace nested_stack_array {
template <class M> inline void copy(ppu_context* ctx, uint32_t dst, uint32_t src, uint32_t data_at, uint32_t count_at,
                                    bool inline_data, uint32_t frame)
{
    M::w32(dst, 0);
    M::w32(dst + 4, 0);
    M::w32(dst + 8, 0);
    if (dst == src) return;
    const int32_t n = (int32_t)M::r32(src + count_at);
    if (n <= 0) {
        M::w32(dst + 4, 0);
        return;
    }
    M::w32(dst + 8, (uint32_t)n);
    M::w32(dst + 4, 0);
    M::w32(dst, memstack::push<M>(ctx, (uint32_t)n * 12u, frame));
    uint32_t count = 0;
    for (uint32_t off = 0, i = 0; (int32_t)i < (int32_t)(count = M::r32(src + count_at)); i++, off += 12) {
        const uint32_t d = M::r32(dst) + off;
        if (!d) continue;
        uint32_t data = M::r32(src + data_at);
        if (inline_data && !data) data = src;
        M::w32(d, 0);
        M::w32(d + 4, 0);
        M::w32(d + 8, 0);
        const uint32_t s = data + off;
        if (d == s) continue;
        const int32_t m = (int32_t)M::r32(s + 4);
        if (m <= 0) {
            M::w32(d + 4, 0);
            continue;
        }
        M::w32(d + 4, 0);
        M::w32(d + 8, (uint32_t)m);
        const uint32_t block = memstack::push<M>(ctx, (uint32_t)m * 12u, frame);
        M::w32(d, block);
        uint32_t inner = 0, to = block, from = 0;
        for (uint32_t j = 0; (int32_t)j < (int32_t)(inner = M::r32(s + 4)); j++, to += 12, from += 12) {
            if (!to) continue;
            const uint32_t e = M::r32(s) + from;
            M::w32(to, M::r32(e));
            M::w32(to + 4, M::r32(e + 4));
            M::w32(to + 8, M::r32(e + 8));
        }
        M::w32(d + 4, inner);
    }
    M::w32(dst + 4, count);
}
}  // namespace nested_stack_array
