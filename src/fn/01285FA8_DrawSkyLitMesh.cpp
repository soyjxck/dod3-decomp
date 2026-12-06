// D3FN 01285FA8 DrawSkyLitMesh ret=none unused=r3,f1 depth=4
// The base pass's draw of one moving mesh, lit by the sky light and by light from all sides (draw_list.h).
#include "d3/draw_list.h"

template <class M> void d3_DrawSkyLitMesh(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    draw_list::draw_sky_lit<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6]);
    ctx->gpr[1] = r1;
}
template void d3_DrawSkyLitMesh<MemDirect>(ppu_context*);
template void d3_DrawSkyLitMesh<MemOverlay>(ppu_context*);
