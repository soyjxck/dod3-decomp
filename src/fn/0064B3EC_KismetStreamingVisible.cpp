// D3FN 0064B3EC KismetStreamingVisible ret=r3 state=wip
// ULevelStreamingKismet slot 0x128: 1 with bit 0x800000 of 0xAC; else with bit 0x10000000 of it, 1 while the word at
// 019BD6DC is 0; else 0.
#include "cpu/decomp.h"

template <class M> void d3_KismetStreamingVisible(ppu_context* ctx)
{
    const uint32_t w = M::r32((uint32_t)ctx->gpr[3] + 0xAC);
    ctx->gpr[3] = (w >> 23 & 1) || ((w >> 28 & 1) && !M::r32(0x019BD6DC)) ? 1 : 0;
}
template void d3_KismetStreamingVisible<MemDirect>(ppu_context*);
template void d3_KismetStreamingVisible<MemOverlay>(ppu_context*);
