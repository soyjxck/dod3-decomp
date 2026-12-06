// D3FN 0061D540 PrimitiveInViews ret=r3 unused=f1 depth=4
// One primitive against every view: (renderer, compact info, views it may be seen in, views whose frustum holds it, depth).
// Draw distances, frustum, occlusion query, hidden ones; what is seen is noted (0061BD78).
#include "d3/visibility.h"

template <class M> void d3_PrimitiveInViews(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    vis::Frustums f;
    const uint32_t r = vis::primitive<M>(ctx, sp - 0x160, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] & 0xFF,
                                         (uint32_t)ctx->gpr[6] & 0xFF, ctx->gpr[7], f);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = r;
}
template void d3_PrimitiveInViews<MemDirect>(ppu_context*);
template void d3_PrimitiveInViews<MemOverlay>(ppu_context*);
