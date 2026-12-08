// D3FN 0064530C LookupWord454 ret=r3 depth=2 state=wip
// (x) (44 callers): the word at 0x454 of what 005E54E8 (x, 0) returns.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_LookupWord454(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0x454);
}
template void d3_LookupWord454<MemDirect>(ppu_context*);
template void d3_LookupWord454<MemOverlay>(ppu_context*);
