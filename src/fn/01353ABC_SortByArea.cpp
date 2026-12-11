// D3FN 01353ABC SortByArea ret=none unused=r3
// UE3's Sort (first, count) (1 caller) over pointers: an explicit stack of ranges, ranges of up to 8 by repeated
// maximum selection, longer ones partitioned about their middle element (swapped to the front), the smaller side pushed
// and the larger looped on, every exchange as the original makes it. Compare(x, y) is positive when y is special (no
// 0x4DC, flag 0x4000000 of 0x4E0, its 8 -> 0x158 byte 3), else y's area less x's (0x4BC * 0x4C0, 32-bit products).
// The original copies a 256-byte zero stack (01A27620) into its frame first; the stack lives on the host here, as
// nothing outside the frame sees it.
#include "cpu/decomp.h"

template <class M> void d3_SortByArea(ppu_context* ctx)
{
    const uint32_t first = (uint32_t)ctx->gpr[3];
    const int32_t num = (int32_t)ctx->gpr[4];
    if (num < 2) return;
    const auto special = [](uint32_t y) {
        return !M::r32(y + 0x4DC) && (M::r32(y + 0x4E0) >> 26 & 1) && M::r8(M::r32(y + 8) + 0x158) == 3;
    };
    const auto area = [](uint32_t o) { return M::r32(o + 0x4BC) * M::r32(o + 0x4C0); };
    const auto cmp = [&](uint32_t x, uint32_t y) { return special(y) ? 1 : (int32_t)(area(y) - area(x)); };
    const auto swap = [](uint32_t a, uint32_t b) {
        const uint32_t va = M::r32(a), vb = M::r32(b);
        M::w32(a, vb);
        M::w32(b, va);
    };
    struct Range {
        uint32_t min, max;
    } stack[32];
    int top = 0;
    stack[0] = { first, first + (uint32_t)(num - 1) * 4u };
    for (; top >= 0; top--) {
        uint32_t lo = stack[top].min, hi = stack[top].max;
        for (;;) {
            const int32_t count = (int32_t)(hi - lo) / 4 + 1;
            if (count <= 8) {
                while (hi > lo) {
                    uint32_t mx = lo;
                    for (uint32_t it = lo + 4; it <= hi; it += 4)
                        if (cmp(M::r32(it), M::r32(mx)) > 0) mx = it;
                    swap(mx, hi);
                    hi -= 4;
                }
                break;
            }
            swap(lo + (uint32_t)(count / 2) * 4u, lo);
            uint32_t imin = lo, imax = hi + 4;
            for (;;) {
                while ((imin += 4) <= hi && cmp(M::r32(imin), M::r32(lo)) <= 0) {}
                while ((imax -= 4) > lo && cmp(M::r32(imax), M::r32(lo)) >= 0) {}
                if (imin > imax) break;
                swap(imin, imax);
            }
            swap(lo, imax);
            if ((int32_t)(imax - 4 - lo) / 4 >= (int32_t)(hi - imin) / 4) {
                if (lo + 4 < imax) stack[top++] = { lo, imax - 4 };
                if (hi > imin) {
                    lo = imin;
                    continue;
                }
            } else {
                if (hi > imin) stack[top++] = { imin, hi };
                if (lo + 4 < imax) {
                    hi = imax - 4;
                    continue;
                }
            }
            break;
        }
    }
}
template void d3_SortByArea<MemDirect>(ppu_context*);
template void d3_SortByArea<MemOverlay>(ppu_context*);
