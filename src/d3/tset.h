/*
 * TSet's destruction and TSparseArray's emptying as the game's code inlines them (set: elements 0 / count 4 / max 8,
 * allocation bits 0x1C or inline at 0xC with bit count 0x20 and bit max 0x24, free list 0x28 / 0x2C, hash 0x34 with
 * size 0x38). The calls (appFree 00010230, appRealloc 0001028C, appMemzero 00EA3AD8) are made in the caller's frame;
 * each pointer is read again where the original reads it again.
 */
#pragma once
#include "cpu/decomp.h"

namespace tset {
// appFree (realloc_ false) or appRealloc(p, 0, 8); returns r3.
template <class M> inline uint32_t call(ppu_context* ctx, bool realloc_, uint32_t p, uint32_t frame)
{
    const uint64_t entry = ctx->gpr[1];
    ctx->gpr[1] = entry - frame;
    ctx->gpr[3] = p;
    if (realloc_) {
        ctx->gpr[4] = 0;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
    } else
        D3_CALL(M, ctx, 00010230);
    ctx->gpr[1] = entry;
    return (uint32_t)ctx->gpr[3];
}

// The hash freed: size 0x38 cleared, 0x34 freed.
template <class M> inline void free_hash(ppu_context* ctx, uint32_t s, uint32_t frame)
{
    const uint32_t h = M::r32(s + 0x34);
    M::w32(s + 0x38, 0);
    if (h) {
        call<M>(ctx, false, h, frame);
        M::w32(s + 0x34, 0);
    }
}

// The set-bit iterator over the allocation bits: fn(index) for each set bit below the bit count, lowest first; the
// bits pointer, the word and the bit count are read again after each fn, as the original reads them.
template <class M, class F> inline void for_each_allocated(uint32_t s, F&& fn)
{
    const auto bits = [&] {
        const uint32_t p = M::r32(s + 0x1C);
        return p ? p : s + 0xC;
    };
    uint32_t w = 0, mask = 0xFFFFFFFFu;
    for (;;) {
        uint32_t word = M::r32(bits() + w * 4) & mask;
        while (!word) {
            w++;
            if ((int32_t)w > ((int32_t)M::r32(s + 0x20) - 1) / 32) return;
            mask = 0xFFFFFFFFu;
            word = M::r32(bits() + w * 4);
        }
        const uint32_t low = word & (0u - word);
        const int32_t i = (int32_t)(w * 32 + (uint32_t)__builtin_ctz(low));
        if (!(i < (int32_t)M::r32(s + 0x20))) return;
        fn(i);
        mask &= ~low;
    }
}

// After the elements: the element array emptied (data reallocated to 0), the free list and bit count cleared, the
// allocation bits reallocated to 0 and freed, and the element data freed.
template <class M> inline void destroy_rest(ppu_context* ctx, uint32_t s, uint32_t frame)
{
    uint32_t bits = M::r32(s + 0x1C);
    const uint32_t max = M::r32(s + 8);
    M::w32(s + 4, 0);
    if (max) {
        const uint32_t d = M::r32(s);
        M::w32(s + 8, 0);
        if (d) {
            const uint32_t nd = call<M>(ctx, true, d, frame);
            bits = M::r32(s + 0x1C);
            M::w32(s, nd);
        }
    }
    M::w32(s + 0x28, 0);
    const uint32_t bmax = M::r32(s + 0x24);
    M::w32(s + 0x2C, 0);
    M::w32(s + 0x20, 0);
    if (bmax) {
        M::w32(s + 0x24, 0);
        if (bits) {
            bits = call<M>(ctx, true, bits, frame);
            M::w32(s + 0x1C, bits);
        }
    }
    if (bits) {
        call<M>(ctx, false, bits, frame);
        M::w32(s + 0x1C, 0);
    }
    const uint32_t d = M::r32(s);
    M::w32(s + 8, 0);
    M::w32(s + 4, 0);
    if (d) {
        call<M>(ctx, false, d, frame);
        M::w32(s, 0);
    }
}
// TSparseArray::Empty(expected) for `elem`-byte elements with an empty destructor: the original's set-bit walk only
// reads (and writes its own frame), so it is left out. The element data emptied to the expected size (count 4 = 0; when
// the max 8 differs: max = expected and appRealloc(data, expected * elem, 8) unless both are 0), the free list (0x28,
// 0x2C) and the bit count (0x20) cleared, and the allocation bits emptied likewise (max 0x24; one word per 32, inline
// up to 4 words at 0xC) and zeroed (00EA3AD8).
template <class M> inline void sparse_empty(ppu_context* ctx, uint32_t s, uint32_t expected, uint32_t elem, uint32_t frame)
{
    const uint64_t entry = ctx->gpr[1];
    const auto call = [&](uint32_t a, uint32_t b, uint32_t c, bool zero) {
        ctx->gpr[1] = entry - frame;
        ctx->gpr[3] = a;
        ctx->gpr[4] = b;
        ctx->gpr[5] = c;
        if (zero) D3_CALL(M, ctx, 00EA3AD8);
        else D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t bits = M::r32(s + 0x1C);
    const uint32_t max = M::r32(s + 8);
    M::w32(s + 4, 0);
    if (max != expected) {
        const uint32_t d = M::r32(s);
        M::w32(s + 8, expected);
        if (d | expected) {
            const uint32_t nd = call(d, expected * elem, 8, false);
            bits = M::r32(s + 0x1C);
            M::w32(s, nd);
        }
    }
    M::w32(s + 0x28, 0);
    const uint32_t bmax = M::r32(s + 0x24);
    M::w32(s + 0x2C, 0);
    M::w32(s + 0x20, 0);
    if (bmax == expected) return;
    M::w32(s + 0x24, expected);
    const int32_t words = ((int32_t)expected + 31) / 32;
    uint32_t p = bits;
    if ((uint32_t)words <= 4) {
        if (p) {
            p = call(p, 0, 8, false);
            M::w32(s + 0x1C, p);
        }
    } else if (p | (uint32_t)words) {
        p = call(p, (uint32_t)words * 4u, 8, false);
        M::w32(s + 0x1C, p);
    }
    if (!words) return;
    call(p ? p : s + 0xC, 0, (uint32_t)words * 4u, true);
}
}  // namespace tset
