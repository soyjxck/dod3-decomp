// D3FN 0135372C SortByObjectKey ret=none unused=r3
// (array, count): sorts 12-byte entries { key2, object, - } in place by (the object's word at 0xF0, key2), unsigned.
// The original's own quicksort, kept move for move (its order of equal entries is the result): ranges of more than 8
// entries are split around their middle entry (swapped to the front first), the larger part kept on a stack of 32 and
// the smaller sorted next; ranges of up to 8 are sorted by moving the largest to the end, the first largest on ties.
#include "cpu/decomp.h"

namespace {
template <class M> inline int order(uint32_t a, uint32_t b)
{
    const uint32_t a1 = M::r32(M::r32(a + 4) + 0xF0), b1 = M::r32(M::r32(b + 4) + 0xF0);
    if (a1 != b1) return a1 < b1 ? -1 : 1;
    const uint32_t a2 = M::r32(a), b2 = M::r32(b);
    return a2 < b2 ? -1 : a2 > b2 ? 1 : 0;
}
template <class M> inline void swap12(uint32_t a, uint32_t b)
{
    for (uint32_t k = 0; k < 12; k += 4) {
        const uint32_t t = M::r32(a + k);
        M::w32(a + k, M::r32(b + k));
        M::w32(b + k, t);
    }
}
inline int32_t div12(uint32_t d) { return (int32_t)d / 12; }
}  // namespace

template <class M> void d3_SortByObjectKey(ppu_context* ctx)
{
    const uint32_t base = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)ctx->gpr[4];
    if (n < 2) return;
    struct Range { uint32_t lo, hi; } stack[32];
    int at = 0;
    stack[0] = { base, base + (uint32_t)n * 12u - 12u };
    for (;;) {
        uint32_t lo = stack[at].lo, hi = stack[at].hi;
        for (;;) {
            const int32_t size = div12(hi - lo) + 1;
            if (size <= 8) {
                if (hi > lo) {
                    uint32_t h = hi;
                    do {
                        uint32_t top = lo;
                        for (uint32_t p = lo + 12; p <= h; p += 12)
                            if (order<M>(p, top) > 0) top = p;
                        swap12<M>(top, h);
                        h -= 12;
                    } while (h > lo);
                }
                break;
            }
            swap12<M>(lo, lo + (uint32_t)(size / 2) * 12u);
            uint32_t i = lo, j = hi + 12;
            for (;;) {
                do i += 12; while (i <= hi && order<M>(i, lo) <= 0);
                do j -= 12; while (j > lo && order<M>(j, lo) >= 0);
                if (i > j) break;
                swap12<M>(i, j);
            }
            const int32_t left = div12(j - lo - 12), right = div12(hi - i);
            swap12<M>(lo, j);
            if (left < right) {
                if (hi > i && at < 32) stack[at++] = { i, hi };
                if (lo + 12 >= j) break;
                hi = j - 12;
            } else {
                if (lo + 12 < j && at < 32) stack[at++] = { lo, j - 12 };
                if (!(hi > i)) break;
                lo = i;
            }
        }
        if (--at < 0) return;
    }
}
template void d3_SortByObjectKey<MemDirect>(ppu_context*);
template void d3_SortByObjectKey<MemOverlay>(ppu_context*);
