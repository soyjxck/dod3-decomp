// D3FN 00E9A4CC StrchrW ret=r3 state=wip
// appStrchr for 16-bit characters (string, character) (41 callers): the address of the first occurrence, or 0 when
// the string ends first.
#include "cpu/decomp.h"

template <class M> void d3_StrchrW(ppu_context* ctx)
{
    uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = (uint32_t)ctx->gpr[4];
    for (uint32_t ch = M::r16(s);; ch = M::r16(s += 2)) {
        if (ch == c) {
            ctx->gpr[3] = s;
            return;
        }
        if (!ch) {
            ctx->gpr[3] = 0;
            return;
        }
    }
}
template void d3_StrchrW<MemDirect>(ppu_context*);
template void d3_StrchrW<MemOverlay>(ppu_context*);
