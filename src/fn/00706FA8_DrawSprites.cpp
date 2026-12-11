// D3FN 00706FA8 DrawSprites ret=r3 unused=f1,v2 depth=2
// A sprite or SubUV emitter's Render(Proxy, PDI, View, DPGIndex): one mesh batch (draw_sprites.h).
// f1, v2 stay unused=: the original's are what its draw (004B9044) leaves or was handed, scratch inside draw_sprites.h.
#include "d3/draw_sprites.h"

template <class M> void d3_DrawSprites(ppu_context* ctx)
{
    ctx->gpr[3] = w3as::draw_sprites<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5], ctx->gpr[6], ctx->gpr[7]);
}
template void d3_DrawSprites<MemDirect>(ppu_context*);
template void d3_DrawSprites<MemOverlay>(ppu_context*);
