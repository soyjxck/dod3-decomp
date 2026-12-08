// D3FN 00E9A620 StrncpyW ret=r3 state=wip
// appStrncpy for 16-bit characters (dest, src, count) (35 callers): copies up to `count` characters, stopping at the
// source's 0, and fills the rest of the count with 0. Returns dest.
#include "cpu/decomp.h"

template <class M> void d3_StrncpyW(ppu_context* ctx)
{
    const uint32_t d0 = (uint32_t)ctx->gpr[3];
    uint32_t d = d0, s = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    if (n) {
        uint32_t c = M::r16(s);
        for (;;) {
            if (!c) {
                for (; n; n--, d += 2) M::w16(d, 0);
                break;
            }
            M::w16(d, (uint16_t)c);
            d += 2;
            if (!--n) break;
            s += 2;
            c = M::r16(s);
        }
    }
    ctx->gpr[3] = d0;
}
template void d3_StrncpyW<MemDirect>(ppu_context*);
template void d3_StrncpyW<MemOverlay>(ppu_context*);
