// D3FN 007205CC DrawParticleSystem ret=none unused=r3 depth=2
// A particle system's DrawDynamicElements(PDI, View, DPGIndex, Flags) (draw_sprites.h).
#include "d3/draw_sprites.h"

template <class M> void d3_DrawParticleSystem(ppu_context* ctx)
{
    w3as::draw_system<M>(ctx, (uint32_t)ctx->gpr[3], ctx->gpr[4], ctx->gpr[5], ctx->gpr[6]);
}
template void d3_DrawParticleSystem<MemDirect>(ppu_context*);
template void d3_DrawParticleSystem<MemOverlay>(ppu_context*);
