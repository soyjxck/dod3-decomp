// D3FN 01354544 SortByGroupThenWeight ret=none unused=r3,f1
// (array, count): sorts 12-byte entries { -, weight (float), group (int) } in place: by group, then by weight from
// the largest. The game's own quicksort, move for move, as 0135372C (the same code with another comparison); this
// comparison never answers "equal": entries with the same group and weight count as the first being larger.
#include "cpu/decomp.h"

namespace {
template <class M> inline int order(uint32_t a, uint32_t b)
{
    const int32_t ga = (int32_t)M::r32(a + 8), gb = (int32_t)M::r32(b + 8);
    if (ga != gb) return ga > gb ? 1 : -1;
    return d3_rf<M>(a + 4) > d3_rf<M>(b + 4) ? -1 : 1;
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

template <class M> void d3_SortByGroupThenWeight(ppu_context* ctx)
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
template void d3_SortByGroupThenWeight<MemDirect>(ppu_context*);
template void d3_SortByGroupThenWeight<MemOverlay>(ppu_context*);
