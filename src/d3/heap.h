/*
 * The game's heap: Doug Lea's malloc (public domain, 2.8), as the game was
 * built with it: 16-byte chunks, no footers, checks that skip a step rather
 * than stop. One heap for everything (01A54ED0) and up to eight for a range
 * of sizes each, listed at 01A585B0. Whoever calls it holds the lock.
 *
 * Every store of the guest's is here, with its value; the checks against the
 * heap's lowest address too, which skip the same steps.
 *
 * The state: +00 map of the small bins, +04 of the trees, +08 size of the
 * "designated victim" (dv), +0C of top, +10 lowest address, +14 dv, +18 top,
 * +1C when to trim, +24 small bins (8 bytes each), +12C trees, +1AC footprint.
 * A chunk: +0 size of the one before if free, +4 size and bits (1: the one
 * before is in use, 2: this one is), +8 next, +C previous, and in a tree
 * +10 +14 children, +18 parent, +1C tree number.
 */
#pragma once
#include "d3/gcm.h"             /* D3_LIFTED */

namespace heap {
enum : uint32_t { kMain = 0x01A54ED0, kRanges = 0x01A585B0, kEmpty = 0x0199EB5C };

inline uint32_t bit(uint32_t i) { return i & 0x20 ? 0 : 1u << (i & 31); }       /* slw of 1 */

inline uint32_t tree_index(uint32_t size)
{
    const uint32_t x = size >> 8;
    if (!x) return 0;
    if (x > 0xFFFF) return 31;
    const uint32_t k = 31 - __builtin_clz(x);
    return (k << 1) + (size >> (k + 7) & 1);
}
inline uint32_t tree_shift(uint32_t i) { return i == 31 ? 0 : 25 - (i >> 1); }

/* what is written at the front and the end of a free chunk */
template <class M> inline void free_head(uint32_t p, uint32_t size)
{
    M::w32(p + 4, size | 1);
    M::w32(p + size, size);
}

template <class M> inline void insert_small(uint32_t m, uint32_t p, uint32_t size)
{
    const uint32_t b = m + 0x24 + (size & ~7u), map = M::r32(m), mine = bit(size >> 3);
    uint32_t f = b;
    if (!(map & mine)) M::w32(m, map | mine);
    else {
        const uint32_t x = M::r32(b + 8);
        if (x >= M::r32(m + 0x10)) f = x;
    }
    M::w32(b + 8, p);
    M::w32(f + 0xC, p);
    M::w32(p + 8, f);
    M::w32(p + 0xC, b);
}

template <class M> inline void insert_large(uint32_t m, uint32_t x, uint32_t size, uint32_t least)
{
    const uint32_t i = tree_index(size), h = m + 0x12C + i * 4;
    M::w32(x + 0x1C, i);
    const uint32_t map = M::r32(m + 4);
    M::w32(x + 0x14, 0);
    M::w32(x + 0x10, 0);
    if (!(map & 1u << i)) {
        M::w32(m + 4, map | 1u << i);
        M::w32(h, x);
        M::w32(x + 0x18, h);
        M::w32(x + 0xC, x);
        M::w32(x + 8, x);
        return;
    }
    uint32_t t = M::r32(h), k = size << tree_shift(i);
    while ((M::r32(t + 4) & ~3u) != size) {
        const uint32_t c = t + 0x10 + (k >> 31) * 4;
        k <<= 1;
        if (const uint32_t n = M::r32(c)) {
            t = n;
            continue;
        }
        if (c < least) return;
        M::w32(c, x);
        M::w32(x + 0x18, t);
        M::w32(x + 0xC, x);
        M::w32(x + 8, x);
        return;
    }
    const uint32_t f = M::r32(t + 8);
    if (t < least || f < least) return;
    M::w32(f + 0xC, x);
    M::w32(t + 8, x);
    M::w32(x + 8, f);
    M::w32(x + 0xC, t);
    M::w32(x + 0x18, 0);
}

template <class M> inline void insert(uint32_t m, uint32_t p, uint32_t size, uint32_t least)
{
    if (size >> 3 < 32) insert_small<M>(m, p, size);
    else insert_large<M>(m, p, size, least);
}

template <class M> inline void unlink_small(uint32_t m, uint32_t p, uint32_t size, uint32_t least)
{
    const uint32_t f = M::r32(p + 8), b = M::r32(p + 0xC);
    if (f == b) {
        M::w32(m, M::r32(m) & ~bit(size >> 3));
        return;
    }
    const uint32_t bin = m + 0x24 + (size & ~7u);
    if ((f != bin && f < least) || (b != bin && b < least)) return;
    M::w32(f + 0xC, b);
    M::w32(b + 8, f);
}

template <class M> inline void unlink_large(uint32_t m, uint32_t x, uint32_t least)
{
    const uint32_t parent = M::r32(x + 0x18), back = M::r32(x + 0xC);
    uint32_t r;
    if (back != x) {
        r = back;
        const uint32_t f = M::r32(x + 8);
        if (f >= least) {
            M::w32(f + 0xC, r);
            M::w32(r + 8, f);
        }
    } else {
        uint32_t at = x + 0x14;
        r = M::r32(at);
        if (!r) r = M::r32(at = x + 0x10);
        if (r) {
            for (;;) {
                uint32_t c = r + 0x14, n = M::r32(c);
                if (!n && !(n = M::r32(c = r + 0x10))) break;
                at = c;
                r = n;
            }
            if (at >= least) M::w32(at, 0);
        }
    }
    if (!parent) return;
    const uint32_t i = M::r32(x + 0x1C), h = m + 0x12C + i * 4;
    if (M::r32(h) == x) {
        M::w32(h, r);
        if (!r) {
            M::w32(m + 4, M::r32(m + 4) & ~bit(i));
            return;
        }
    } else if (parent >= least) M::w32(parent + (M::r32(parent + 0x10) == x ? 0x10 : 0x14), r);
    if (!r || r < least) return;
    M::w32(r + 0x18, parent);
    const uint32_t c0 = M::r32(x + 0x10);
    if (c0 && c0 >= least) {
        M::w32(r + 0x10, c0);
        M::w32(c0 + 0x18, r);
    }
    const uint32_t c1 = M::r32(x + 0x14);
    if (c1 && c1 >= least) {
        M::w32(r + 0x14, c1);
        M::w32(c1 + 0x18, r);
    }
}

template <class M> inline void use_whole(uint32_t p, uint32_t size)
{
    M::w32(p + 4, size | 3);
    M::w32(p + size + 4, M::r32(p + size + 4) | 1);
}

/* The rest of a split chunk becomes the dv; the old dv goes to its bin. */
template <class M> inline void new_dv(uint32_t m, uint32_t r, uint32_t size)
{
    if (const uint32_t old = M::r32(m + 8)) insert_small<M>(m, M::r32(m + 0x14), old);
    M::w32(m + 8, size);
    M::w32(m + 0x14, r);
}

/* 8C31E4: the best fit for a large request, from the trees. 0: none. */
template <class M> inline uint32_t tree_malloc_large(uint32_t m, uint32_t nb)
{
    const uint32_t i = tree_index(nb);
    uint32_t v = 0, left = 0u - nb, t = M::r32(m + 0x12C + i * 4);
    if (t) {
        uint32_t k = nb << tree_shift(i), right = 0;
        for (;;) {
            const uint32_t over = (M::r32(t + 4) & ~3u) - nb;
            if (over < left) {
                v = t;
                if (!(left = over)) break;
            }
            const uint32_t c1 = M::r32(t + 0x14);
            t = M::r32(t + 0x10 + (k >> 31) * 4);
            if (c1 && c1 != t) right = c1;
            if (!t) {
                t = right;
                break;
            }
            k <<= 1;
        }
    }
    if (!t && !v) {
        const uint32_t above = bit(i) << 1, map = (above | (0u - above)) & M::r32(m + 4);
        if (map) t = M::r32(m + 0x12C + __builtin_ctz(map) * 4);
    }
    while (t && left) {                 /* (an exact fit: the guest goes on looking, and finds no better one) */
        const uint32_t over = (M::r32(t + 4) & ~3u) - nb;
        const bool better = over < left;
        v = better ? t : v;
        left = better ? over : left;
        const uint32_t c0 = M::r32(t + 0x10);
        t = c0 ? c0 : M::r32(t + 0x14);
    }
    if (!v || left >= M::r32(m + 8) - nb) return 0;
    const uint32_t least = M::r32(m + 0x10), r = v + nb;
    if (v < least || v >= r) return 0;
    unlink_large<M>(m, v, least);
    if (left < 16) use_whole<M>(v, nb + left);
    else {
        M::w32(v + 4, nb | 3);
        free_head<M>(r, left);
        insert<M>(m, r, left, least);
    }
    return v + 8;
}

/* 8C2EEC: for a small request, the smallest chunk of the trees. 0: none. */
template <class M> inline uint32_t tree_malloc_small(uint32_t m, uint32_t map, uint32_t nb)
{
    const uint32_t least = M::r32(m + 0x10);
    uint32_t t = M::r32(m + 0x12C + __builtin_ctz(map) * 4), v = t, left = (M::r32(t + 4) & ~3u) - nb;
    for (;;) {
        const uint32_t c0 = M::r32(t + 0x10);
        t = c0 ? c0 : M::r32(t + 0x14);
        if (!t) break;
        const uint32_t over = (M::r32(t + 4) & ~3u) - nb;
        if (over < left) {
            left = over;
            v = t;
        }
    }
    const uint32_t r = v + nb;
    if (v < least || v >= r) return 0;
    unlink_large<M>(m, v, least);
    if (left < 16) use_whole<M>(v, nb + left);
    else {
        M::w32(v + 4, nb | 3);
        free_head<M>(r, left);
        new_dv<M>(m, r, left);
    }
    return v + 8;
}

/* The first chunk of small bin i, taken off it. */
template <class M> inline uint32_t take_small(uint32_t m, uint32_t map, uint32_t i)
{
    const uint32_t b = m + 0x24 + i * 8, p = M::r32(b + 8), f = M::r32(p + 8);
    if (f == b) M::w32(m, map & ~bit(i));
    else if (f >= M::r32(m + 0x10)) {
        M::w32(b + 8, f);
        M::w32(f + 0xC, b);
    }
    return p;
}

/* 8C425C (the main heap) and 8C3EE0 (any): malloc. */
template <class M> inline uint32_t alloc(ppu_context* ctx, uint32_t m, uint32_t bytes)
{
    uint32_t nb;
    if (bytes <= 0xEC) {
        nb = bytes < 11 ? 16 : (bytes + 19) & ~15u;
        uint32_t i = nb >> 3;
        const uint32_t map = M::r32(m), bits = map >> i;
        if (bits & 3) {
            i += ~bits & 1;
            const uint32_t p = take_small<M>(m, map, i);
            use_whole<M>(p, i * 8);
            return p + 8;
        }
        if (nb > M::r32(m + 8)) {
            if (bits) {
                i = __builtin_ctz(bits << i);           /* (neither of the two lowest is set) */
                const uint32_t p = take_small<M>(m, map, i);
                const uint32_t left = i * 8 - nb, r = p + nb;
                M::w32(p + 4, nb | 3);
                free_head<M>(r, left);
                new_dv<M>(m, r, left);
                return p + 8;
            }
            if (const uint32_t trees = M::r32(m + 4))
                if (const uint32_t mem = tree_malloc_small<M>(m, trees, nb)) return mem;
        }
    } else if (bytes >= 0xFFFFFFC0u) nb = 0xFFFFFFFFu;
    else {
        nb = (bytes + 19) & ~15u;
        if (M::r32(m + 4))
            if (const uint32_t mem = tree_malloc_large<M>(m, nb)) return mem;
    }
    const uint32_t dv = M::r32(m + 8);
    if (nb <= dv) {
        const uint32_t left = dv - nb, p = M::r32(m + 0x14);
        if (left >= 16) {
            const uint32_t r = p + nb;
            M::w32(m + 8, left);
            M::w32(m + 0x14, r);
            free_head<M>(r, left);
            M::w32(p + 4, nb | 3);
        } else {
            M::w32(m + 8, 0);
            M::w32(m + 0x14, 0);
            use_whole<M>(p, dv);
        }
        return p + 8;
    }
    const uint32_t top = M::r32(m + 0xC);
    if (nb < top) {
        const uint32_t left = top - nb, p = M::r32(m + 0x18), r = p + nb;
        M::w32(m + 0xC, left);
        M::w32(m + 0x18, r);
        M::w32(r + 4, left | 1);
        M::w32(p + 4, nb | 3);
        return p + 8;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = m;
    ctx->gpr[4] = nb;
    D3_CALL(M, ctx, 008C38B4);          /* more memory from the system */
    ctx->gpr[1] = sp;
    return (uint32_t)ctx->gpr[3];
}

/* 8C2768 (the main heap) and 8C1FDC (any): free. False, with nothing done: a chunk the system gave by itself. */
template <class M> inline bool release(ppu_context* ctx, uint32_t m, uint32_t mem)
{
    if (!mem) return true;
    uint32_t p = mem - 8;
    const uint32_t least = M::r32(m + 0x10);
    if (p < least) return true;
    const uint32_t head = M::r32(mem - 4);
    if (!(head & 2)) return true;
    uint32_t size = head & ~3u;
    const uint32_t next = p + size;
    if (!(head & 1)) {
        const uint32_t before = M::r32(mem - 8);
        if (before & 1) return false;
        p -= before;
        size += before;
        if (p < least) return true;
        if (p == M::r32(m + 0x14)) {
            const uint32_t h = M::r32(next + 4);
            if ((h & 3) == 3) {
                M::w32(m + 8, size);
                M::w32(next + 4, h & ~1u);
                free_head<M>(p, size);
                return true;
            }
        } else if (before >> 3 < 32) unlink_small<M>(m, p, before, least);
        else unlink_large<M>(m, p, least);
    }
    if (p >= next) return true;
    const uint32_t h = M::r32(next + 4);
    if (!(h & 1)) return true;
    if (h & 2) {
        M::w32(next + 4, h & ~1u);
        free_head<M>(p, size);
    } else {
        if (next == M::r32(m + 0x18)) {
            size += M::r32(m + 0xC);
            M::w32(m + 0x18, p);
            M::w32(m + 0xC, size);
            M::w32(p + 4, size | 1);
            const uint32_t trim = M::r32(m + 0x1C);
            if (p == M::r32(m + 0x14)) {
                M::w32(m + 0x14, 0);
                M::w32(m + 8, 0);
            }
            if (size > trim) {
                const uint64_t sp = ctx->gpr[1];
                ctx->gpr[1] = sp - 0x90;
                ctx->gpr[3] = m;
                ctx->gpr[4] = 0;
                D3_CALL(M, ctx, 008C1B78);      /* memory back to the system */
                ctx->gpr[1] = sp;
            }
            return true;
        }
        if (next == M::r32(m + 0x14)) {
            size += M::r32(m + 8);
            M::w32(m + 0x14, p);
            M::w32(m + 8, size);
            free_head<M>(p, size);
            return true;
        }
        size += h & ~3u;
        if (h >> 3 < 32) unlink_small<M>(m, next, h, least);
        else unlink_large<M>(m, next, least);
        free_head<M>(p, size);
        if (p == M::r32(m + 0x14)) {
            M::w32(m + 8, size);
            return true;
        }
    }
    insert<M>(m, p, size, least);
    return true;
}

/* How much of a block its owner may use; 0 for one that is not in use. */
template <class M> inline uint32_t usable(uint32_t mem)
{
    const uint32_t head = M::r32(mem - 4);
    if (!(head & 2)) return 0;
    return (head & ~3u) - (!(head & 1) && (M::r32(mem - 8) & 1) ? 8 : 4);
}

/* The heap for blocks of this size, or 0: the main one. */
template <class M> inline uint32_t range(uint32_t size)
{
    for (uint32_t e = kRanges; e != kRanges + 8 * 12; e += 12)
        if (const uint32_t m = M::r32(e))
            if (size >= M::r32(e + 4) && size <= M::r32(e + 8)) return m;
    return 0;
}

/* 8CDA38: FMalloc's Free. The registers are as at its entry when it returns false. */
template <class M> inline bool free_any(ppu_context* ctx, uint32_t mem)
{
    if (mem == M::r32(kEmpty)) return true;
    const uint32_t m = range<M>(mem ? usable<M>(mem) : 0);
    return release<M>(ctx, m ? m : kMain, mem);
}

/* 8CD6A0: FMalloc's Malloc(size, alignment). */
template <class M> inline uint32_t malloc_any(ppu_context* ctx, uint64_t self, uint32_t size, uint32_t align)
{
    const uint32_t m0 = range<M>(((size + 19) & ~15u) - 4), m = m0 ? m0 : kMain;
    const uint64_t sp = ctx->gpr[1];
    uint32_t p;
    if (align <= 16) p = alloc<M>(ctx, m, size);
    else {
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = m;
        ctx->gpr[4] = align;
        ctx->gpr[5] = size;
        D3_CALL(M, ctx, 008C45F0);
        ctx->gpr[1] = sp;
        p = (uint32_t)ctx->gpr[3];
    }
    if (!p) {
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = self;
        ctx->gpr[4] = size;
        D3_CALL(M, ctx, 008CD5D8);      /* out of memory */
        ctx->gpr[1] = sp;
    }
    return p;
}
}  // namespace heap
