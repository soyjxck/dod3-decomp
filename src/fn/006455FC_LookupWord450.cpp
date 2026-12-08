// D3FN 006455FC LookupWord450 ret=r3 depth=2 state=wip
// (x) (20 callers): the word at 0x450 of what 005E54E8 (x, 0) returns.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_LookupWord450(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0x450);
}
template void d3_LookupWord450<MemDirect>(ppu_context*);
template void d3_LookupWord450<MemOverlay>(ppu_context*);
