/*
 * TSet's destruction and TSparseArray's emptying as the game's code inlines them (set: elements 0 / count 4 / max 8,
 * allocation bits 0x1C or inline at 0xC with bit count 0x20 and bit max 0x24, free list 0x28 / 0x2C, hash 0x34 with
 * size 0x38). The calls (appFree 00010230, appRealloc 0001028C, appMemzero 00EA3AD8) are made in the caller's frame;
 * each pointer is read again where the original reads it again.
 */
#pragma once
#include "cpu/decomp.h"
#include "d3/mem_stack.h"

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
    ctx->gpr[3] = d;            // the original's last word in r3: the data word, or appFree's answer below when it is freed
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
template <class M>
inline void sparse_empty(ppu_context* ctx, uint32_t s, uint32_t expected, uint32_t elem, uint32_t frame)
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
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) for 16-byte elements { key, -, hash next 8, hash
// index 0xC } with `hash` the hash of the element at the address it is given: the bucket count wanted is 1 below 4
// elements, else the power of two at or above elements / 2 + 8. With elements above 0 and no hash yet, too small a
// hash, or (when shrinking is allowed) too large a one: the hash is freed (appRealloc to 0), the new size stored,
// allocated (inline at 0x30 for one bucket; appRealloc for more), every bucket set to -1, and every allocated element
// hashed in again in index order (TConstSetBitIterator, as the original reads it). r3 = 1 when it rehashed, else 0. The
// calls are made in a frame of `frame` bytes; other element layouts give their size and the next / index offsets.
template <class M, class H>
inline void conditional_rehash(ppu_context* ctx, uint32_t s, uint32_t n, bool shrink, H&& hash, uint32_t frame = 0xB0,
                               uint32_t elem = 16, uint32_t next_at = 8, uint32_t index_at = 0xC, uint32_t stack = 0)
{
    uint32_t want = 1;
    if (n >= 4) {
        const uint32_t arg = (n >> 1) + 8;
        const uint32_t clz1 = arg - 1 ? (uint32_t)__builtin_clz(arg - 1) : 32;
        const uint32_t clz0 = arg ? (uint32_t)__builtin_clz(arg) : 32;
        want = 1u << ((32 - clz1) & (clz0 == 32 ? 0u : ~0u));
    }
    ctx->gpr[3] = 0;
    if ((int32_t)n <= 0) return;
    const int32_t hs = (int32_t)M::r32(s + 0x38);
    if (hs && !(hs < (int32_t)want) && (hs <= (int32_t)want || !shrink)) return;
    const uint64_t entry = ctx->gpr[1];
    const auto realloc_ = [&](uint32_t p, uint32_t bytes) {
        ctx->gpr[1] = entry - frame;
        ctx->gpr[3] = p;
        ctx->gpr[4] = bytes;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t size = want;
    if (stack) {
        // A memory stack allocator: nothing is freed; more than one bucket takes a fresh block from it.
        M::w32(s + 0x38, want);
        if (size > 1) M::w32(s + 0x34, memstack::push_on<M>(ctx, stack, size * 4, frame));
    } else {
        uint32_t h = M::r32(s + 0x34);
        M::w32(s + 0x38, want);
        if (h) {
            h = realloc_(h, 0);
            size = M::r32(s + 0x38);
            M::w32(s + 0x34, h);
        }
        if (size) {
            if (size <= 1) {
                if (h) M::w32(s + 0x34, realloc_(h, 0));
            } else
                M::w32(s + 0x34, realloc_(h, size * 4));
        }
    }
    if (size) {
        for (int32_t i = 0; i < (int32_t)M::r32(s + 0x38); i++) {
            uint32_t heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(heads + (((uint32_t)i & (M::r32(s + 0x38) - 1)) << 2), 0xFFFFFFFFu);
        }
        // TConstSetBitIterator over the allocation bits.
        uint32_t word = 0, base = 0, unvisited = ~0u, mask = 0;
        int32_t cur;
        const auto find = [&]() {
            uint32_t bits = M::r32(s + 0x1C);
            if (!bits) bits = s + 0xC;
            uint32_t rem = M::r32(bits + word * 4) & unvisited;
            while (!rem) {
                word++;
                base += 32;
                const int32_t num = (int32_t)M::r32(s + 0x20);
                if ((int32_t)word > (num - 1) / 32) {
                    cur = num;
                    return;
                }
                rem = M::r32(bits + word * 4);
                unvisited = ~0u;
            }
            mask = (rem & (rem - 1)) ^ rem;
            cur = (int32_t)(base + 31 - (uint32_t)__builtin_clz(mask));
        };
        find();
        while (cur < (int32_t)M::r32(s + 0x20)) {
            const uint32_t e = M::r32(s) + (uint32_t)cur * elem;
            const uint32_t hi = hash(e) & (M::r32(s + 0x38) - 1);
            M::w32(e + index_at, hi);
            uint32_t heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(e + next_at, M::r32(heads + ((hi & (M::r32(s + 0x38) - 1)) << 2)));
            heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(heads + ((hi & (M::r32(s + 0x38) - 1)) << 2), (uint32_t)cur);
            unvisited &= ~mask;
            find();
        }
    }
    ctx->gpr[3] = 1;
}
}  // namespace tset
