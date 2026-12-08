// D3FN 00E1D658 SetBackStencilFunc ret=none state=wip
// cellGcmSetBackStencilFunc (context, function, reference, mask) (2 callers): method 0x350 with three words. Not
// enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D658);

template <class M> void d3_SetBackStencilFunc(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1D658);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 12, (uint32_t)ctx->gpr[6]);
    M::w32(cur, 0x000C0350u);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur + 8, (uint32_t)ctx->gpr[5]);
}
template void d3_SetBackStencilFunc<MemDirect>(ppu_context*);
template void d3_SetBackStencilFunc<MemOverlay>(ppu_context*);
