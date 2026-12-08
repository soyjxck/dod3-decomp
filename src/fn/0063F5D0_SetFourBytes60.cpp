// D3FN 0063F5D0 SetFourBytes60 ret=none state=wip
// (object, a, b, c, d) (3 callers): the bytes 0x61, 0x62, 0x63 and 0x60 set to a, b, c and d.
#include "cpu/decomp.h"

template <class M> void d3_SetFourBytes60(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    M::w8(o + 0x61, (uint8_t)ctx->gpr[4]);
    M::w8(o + 0x62, (uint8_t)ctx->gpr[5]);
    M::w8(o + 0x63, (uint8_t)ctx->gpr[6]);
    M::w8(o + 0x60, (uint8_t)ctx->gpr[7]);
}
template void d3_SetFourBytes60<MemDirect>(ppu_context*);
template void d3_SetFourBytes60<MemOverlay>(ppu_context*);
