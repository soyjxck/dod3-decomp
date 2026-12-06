// D3FN 00339D28 SetSharedLight ret=none unused=r3,f1 depth=3
// What the light of a drawing policy sets for all its meshes: (light's policy, vertex parameters, pixel parameters, vertex
// shader, pixel shader, vertex factory or 0, -, view).
#include "d3/draw_list.h"

D3_LIFTED_DECL(00339D28);

template <class M> void d3_SetSharedLight(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1], r3 = ctx->gpr[3];
    if (!draw_list::light_shared<M>(ctx, r1 - 0x120, (uint32_t)r3, (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6],
                                    (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8], (uint32_t)ctx->gpr[10]))
        return D3_LIFTED(M, ctx, 00339D28);
    ctx->gpr[1] = r1;
}
template void d3_SetSharedLight<MemDirect>(ppu_context*);
template void d3_SetSharedLight<MemOverlay>(ppu_context*);
