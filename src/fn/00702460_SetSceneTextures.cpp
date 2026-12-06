// D3FN 00702460 SetSceneTextures ret=none unused=r3 depth=3
// A pixel shader's parameters for the scene's own pictures: (parameters, view, pixel shader or null, filter 0 to 4, where the
// scene colour's address is, is the depth read).
#include "d3/scene_textures.h"

D3_LIFTED_DECL(00702460);

template <class M> void d3_SetSceneTextures(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4], shader = (uint32_t)ctx->gpr[5];
    const uint32_t filter = (uint32_t)ctx->gpr[6], colour = (uint32_t)ctx->gpr[7], depth = (uint32_t)ctx->gpr[8];
    const uint32_t states[5] = { scene_textures::kState, 0x01AD8778, 0x01AE9FD0, 0x01AE9FF0, 0x01AEA010 };
    const uint32_t state = states[filter <= 4 ? filter : 0];
    if (!scene_textures::simple<M>(p) || (M::r16(p + 2) && !M::r8(state + 0x18))) return D3_LIFTED(M, ctx, 00702460);
    const uint32_t rhi = shader ? M::r32(shader + 0x30) : 0;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xC0;
    scene_textures::set<M>(ctx, p, view, rhi, state, colour, depth);
    ctx->gpr[1] = sp;
}
template void d3_SetSceneTextures<MemDirect>(ppu_context*);
template void d3_SetSceneTextures<MemOverlay>(ppu_context*);
