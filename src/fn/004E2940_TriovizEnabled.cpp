// D3FN 004E2940 TriovizEnabled ret=r3 state=wip
// UDwTriovizImplEffect slot 0x128 (effect, view) (3 callers): 0 unless bit 0x20 of the view's 0 -> 0x18 is set; then
// bit 0x40000000 of the effect's 0x3C.
#include "cpu/decomp.h"

template <class M> void d3_TriovizEnabled(ppu_context* ctx)
{
    const uint32_t w = M::r32(M::r32((uint32_t)ctx->gpr[4]) + 0x18) | 1;
    ctx->gpr[3] = (w & 0x20) ? M::r32((uint32_t)ctx->gpr[3] + 0x3C) >> 30 & 1 : 0;
}
template void d3_TriovizEnabled<MemDirect>(ppu_context*);
template void d3_TriovizEnabled<MemOverlay>(ppu_context*);
