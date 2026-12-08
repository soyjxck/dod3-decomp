// D3FN 00656D7C Slot3CCFloat ret=f1 depth=2 state=wip
// (object) (27 callers): the float at 0x3CC of what 005E54E8 (object, 0) gives.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_Slot3CCFloat(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    ctx->fpr[1] = (double)d3_rf<M>((uint32_t)ctx->gpr[3] + 0x3CC);
}
template void d3_Slot3CCFloat<MemDirect>(ppu_context*);
template void d3_Slot3CCFloat<MemOverlay>(ppu_context*);
