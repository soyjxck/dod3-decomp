// D3FN 01250C50 SetSharedShadowMap ret=none unused=r3,f1 depth=3
// What all meshes of a drawing policy share, with a light map and a shadow map: (policy, view, bound shaders).
#include "d3/draw_list.h"

template <class M> void d3_SetSharedShadowMap(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    draw_list::set_shared<M, draw_list::ShadowMap>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5]);
    ctx->gpr[1] = r1;
}
template void d3_SetSharedShadowMap<MemDirect>(ppu_context*);
template void d3_SetSharedShadowMap<MemOverlay>(ppu_context*);
