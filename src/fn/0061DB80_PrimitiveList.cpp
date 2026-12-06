// D3FN 0061DB80 PrimitiveList ret=none unused=r3 depth=5
// Primitives against every view, with their LOD children: (renderer, compact infos, their number, views they may be
// seen in, views whose frustum holds them, depth).
#include "d3/visibility.h"

template <class M> void d3_PrimitiveList(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    vis::Frustums f;
    vis::list<M>(ctx, sp, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (int32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6] & 0xFF,
                 (uint32_t)ctx->gpr[7] & 0xFF, ctx->gpr[8], f);
    ctx->gpr[1] = sp;
}
template void d3_PrimitiveList<MemDirect>(ppu_context*);
template void d3_PrimitiveList<MemOverlay>(ppu_context*);
