// D3FN 007205CC DrawParticleSystem ret=r3 depth=2
// A particle system's DrawDynamicElements(PDI, View, DPGIndex, Flags) (draw_sprites.h).
// r3 is left as the original leaves it: the proxy (00018EF0 hands it back) when bit 10 of its +4's +0x34 is set, else 0.
#include "d3/draw_sprites.h"

template <class M> void d3_DrawParticleSystem(ppu_context* ctx)
{
    const uint64_t proxy = ctx->gpr[3];
    w3as::draw_system<M>(ctx, (uint32_t)ctx->gpr[3], ctx->gpr[4], ctx->gpr[5], ctx->gpr[6]);
    ctx->gpr[3] = (M::r32(M::r32((uint32_t)proxy + 4) + 0x34) >> 10 & 1) ? proxy : 0;
}
template void d3_DrawParticleSystem<MemDirect>(ppu_context*);
template void d3_DrawParticleSystem<MemOverlay>(ppu_context*);
