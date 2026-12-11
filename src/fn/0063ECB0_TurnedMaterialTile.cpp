// D3FN 0063ECB0 turned_material_tile ret=none unused=r3,v2 depth=5
// A tile of a material, turned about a point of it.
// r3 stays unused=: the original's is 0063DE2C's (the pop: slack count or realloc'd array), kept only inside canvas.h.
#include "d3/canvas.h"

template <class M> void d3_turned_material_tile(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    canvas::turned_material_tile<M>(ctx, (uint32_t)r1, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)(ctx->gpr[5] >> 32),
                                    (uint32_t)ctx->gpr[5], (uint32_t)(ctx->gpr[6] >> 32), (float)ctx->fpr[1], (float)ctx->fpr[2],
                                    (float)ctx->fpr[3], (float)ctx->fpr[4], (float)ctx->fpr[5], (float)ctx->fpr[6], (float)ctx->fpr[7],
                                    (float)ctx->fpr[8]);
    ctx->gpr[1] = r1;
}
template void d3_turned_material_tile<MemDirect>(ppu_context*);
template void d3_turned_material_tile<MemOverlay>(ppu_context*);
