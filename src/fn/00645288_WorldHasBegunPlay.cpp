// D3FN 00645288 WorldHasBegunPlay ret=r3 state=wip
// (world) (67 callers): with a persistent level (0x50) holding actors (0x40) and a world info (005E54E8 (world, 0),
// inlined: d3/world_info.h), its flag 0x00800000 of 0x330 (bBegunPlay), else 0.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_WorldHasBegunPlay(ppu_context* ctx)
{
    const uint32_t w = (uint32_t)ctx->gpr[3];
    const uint32_t l = M::r32(w + 0x50);
    ctx->gpr[4] = 0;
    if (!l || !M::r32(l + 0x40)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t info = world_info<M>(w);
    ctx->gpr[3] = info ? (M::r32(info + 0x330) >> 23 & 1) : 0;
}
template void d3_WorldHasBegunPlay<MemDirect>(ppu_context*);
template void d3_WorldHasBegunPlay<MemOverlay>(ppu_context*);
