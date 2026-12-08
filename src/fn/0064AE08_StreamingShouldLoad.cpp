// D3FN 0064AE08 StreamingShouldLoad ret=r3 depth=2 state=wip
// ULevelStreamingAlwaysLoaded slot 0x124: bit 0x1000000 of its 0xAC when 005E54E8 (0199B880's word, 0) finds a thing
// whose 0x434 -> 0x290 is set; else 1.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_StreamingShouldLoad(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], g = M::r32(0x0199B880);
    ctx->gpr[3] = 1;
    if (!g) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = g;
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    const uint32_t a = M::r32((uint32_t)ctx->gpr[3] + 0x434);
    ctx->gpr[3] = a && M::r32(a + 0x290) ? M::r32(s + 0xAC) >> 24 & 1 : 1;
}
template void d3_StreamingShouldLoad<MemDirect>(ppu_context*);
template void d3_StreamingShouldLoad<MemOverlay>(ppu_context*);
