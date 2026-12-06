// D3FN 012A1630 DrawElementShadowMap ret=none unused=r3,f1 depth=2 state=wip
// One mesh of a draw list, with a light map and a shadow map: (-, view, mesh of the list, its record, &is the policy set).
// (state=wip on purpose: the list walk has it inside, this file is only for testing it alone.)
#include "d3/draw_list.h"

template <class M> void d3_DrawElementShadowMap(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    draw_list::draw_element<M, draw_list::ShadowMap>(ctx, (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7]);
    ctx->gpr[1] = r1;
}
template void d3_DrawElementShadowMap<MemDirect>(ppu_context*);
template void d3_DrawElementShadowMap<MemOverlay>(ppu_context*);
