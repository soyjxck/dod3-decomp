// D3FN 008AEE74 StrnicmpW ret=r3 state=wip
// appStrnicmp for 16-bit characters (a, b, count) (29 callers): compares at most `count` characters with a..z folded
// to upper case; 0 when equal (both ended, or the count ran out), else the folded difference a - b.
#include "cpu/decomp.h"

template <class M> void d3_StrnicmpW(ppu_context* ctx)
{
    uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    const auto fold = [](uint32_t c) { return c >= 97 && c <= 122 ? c - 32 : c; };
    for (;; a += 2, b += 2, n--) {
        uint32_t c = M::r16(a);
        if ((!c && !M::r16(b)) || !n) {
            ctx->gpr[3] = 0;
            return;
        }
        c = fold(c);
        const uint32_t d = fold(M::r16(b));
        if ((c ^ d) & 0xFFFF) {
            ctx->gpr[3] = (uint64_t)((int64_t)(c & 0xFFFF) - (int64_t)(d & 0xFFFF));
            return;
        }
    }
}
template void d3_StrnicmpW<MemDirect>(ppu_context*);
template void d3_StrnicmpW<MemOverlay>(ppu_context*);
