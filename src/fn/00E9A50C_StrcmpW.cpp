// D3FN 00E9A50C StrcmpW ret=r3 state=wip
// appStrcmp for 16-bit characters (a, b) (15 callers): 0 when equal, else -1 or 1 by the first differing character
// (unsigned).
#include "cpu/decomp.h"

template <class M> void d3_StrcmpW(ppu_context* ctx)
{
    uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4];
    uint32_t ca = M::r16(a), cb = M::r16(b);
    while (ca == cb) {
        if (!ca) {
            ctx->gpr[3] = 0;
            return;
        }
        a += 2;
        b += 2;
        ca = M::r16(a);
        cb = M::r16(b);
    }
    ctx->gpr[3] = ca < cb ? ~0ull : 1;
}
template void d3_StrcmpW<MemDirect>(ppu_context*);
template void d3_StrcmpW<MemOverlay>(ppu_context*);
