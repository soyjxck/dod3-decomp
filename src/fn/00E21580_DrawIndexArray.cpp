// D3FN 00E21580 DrawIndexArray ret=none unused=r3 depth=1
// cellGcmSetDrawIndexArray(context, mode, count, type, location, indices).
#include "d3/draw.h"

D3_LIFTED_DECL(00E21580);

template <class M> void d3_DrawIndexArray(ppu_context* ctx)
{
    if (!draw::index_array<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6],
                              (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8]))
        D3_LIFTED(M, ctx, 00E21580);
}
template void d3_DrawIndexArray<MemDirect>(ppu_context*);
template void d3_DrawIndexArray<MemOverlay>(ppu_context*);
