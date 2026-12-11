// D3FN 00FF6AE0 SortByFloatKey ret=none unused=f1,r3
// (array, count): sorts an array of object addresses by each object's float at 0x14, as the game's own quicksort does
// it, move for move (the order of near-equal keys is its result). Its comparisons are differences against the constant
// at 0008B6F0: ranges of more than 8 are split around their middle entry (swapped to the front first), the larger part
// kept on a stack of 32 and the smaller sorted next; ranges of up to 8 are sorted by moving the largest to the end.
#include "cpu/decomp.h"

namespace {
template <class M> inline float key(uint32_t at) { return d3_rf<M>(M::r32(at) + 0x14); }
template <class M> inline void swap4(uint32_t a, uint32_t b)
{
    const uint32_t t = M::r32(a);
    M::w32(a, M::r32(b));
    M::w32(b, t);
}
inline int32_t div4(uint32_t d) { return (int32_t)d / 4; }
}  // namespace

template <class M> void d3_SortByFloatKey(ppu_context* ctx)
{
    const uint32_t base = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)ctx->gpr[4];
    if (n < 2) return;
    const float c = d3_rf<M>(0x0008B6F0);
    struct Range { uint32_t lo, hi; } stack[32];
    int at = 0;
    stack[0] = { base, base + (uint32_t)n * 4u - 4u };
    for (;;) {
        uint32_t lo = stack[at].lo, hi = stack[at].hi;
        for (;;) {
            const int32_t size = div4(hi - lo) + 1;
            if (size <= 8) {
                if (hi > lo) {
                    uint32_t h = hi;
                    do {
                        uint32_t top = lo;
                        for (uint32_t p = lo + 4; p <= h; p += 4)
                            if (!(key<M>(top) - key<M>(p) >= c)) top = p;
                        swap4<M>(top, h);
                        h -= 4;
                    } while (h > lo);
                }
                break;
            }
            swap4<M>(lo, lo + (uint32_t)(size / 2) * 4u);
            uint32_t i = lo, j = hi + 4;
            for (;;) {
                do i += 4; while (i <= hi && key<M>(lo) - key<M>(i) >= c);
                do j -= 4; while (j > lo && key<M>(lo) - key<M>(j) < c);
                if (i > j) break;
                swap4<M>(i, j);
            }
            const int32_t left = div4(j - lo - 4), right = div4(hi - i);
            swap4<M>(lo, j);
            if (left < right) {
                if (hi > i && at < 32) stack[at++] = { i, hi };
                if (lo + 4 >= j) break;
                hi = j - 4;
            } else {
                if (lo + 4 < j && at < 32) stack[at++] = { lo, j - 4 };
                if (!(hi > i)) break;
                lo = i;
            }
        }
        if (--at < 0) return;
    }
}
template void d3_SortByFloatKey<MemDirect>(ppu_context*);
template void d3_SortByFloatKey<MemOverlay>(ppu_context*);
