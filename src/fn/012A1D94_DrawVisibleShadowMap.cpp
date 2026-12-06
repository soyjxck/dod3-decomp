// D3FN 012A1D94 DrawVisibleShadowMap ret=r3 unused=f1 depth=2
// Draws the meshes of a static mesh draw list that a view sees, with a light map and a shadow map: (list, view, bit map of the meshes seen). Answers
// whether there were any.
#include "d3/draw_list.h"

template <class M> void d3_DrawVisibleShadowMap(ppu_context* ctx)
{
    const uint32_t view = (uint32_t)ctx->gpr[4];
    const uint64_t r1 = ctx->gpr[1], sp = r1 - 0xD0;
    const bool any = draw_list::visible<M, draw_list::ShadowMap::kLink, draw_list::ShadowMap::kElement>(
        (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[5], (uint32_t)sp + 0x70, [&](uint32_t link, uint32_t element, uint32_t set) {
            ctx->gpr[1] = sp;
            draw_list::draw_element<M, draw_list::ShadowMap>(ctx, view, element, link, set);
        });
    ctx->gpr[1] = r1;
    ctx->gpr[3] = any;
}
template void d3_DrawVisibleShadowMap<MemDirect>(ppu_context*);
template void d3_DrawVisibleShadowMap<MemOverlay>(ppu_context*);
