// D3FN 00E1D5A4 SetStencilFunc ret=none state=wip
// cellGcmSetStencilFunc (context, function, reference, mask) (2 callers): method 0x330 with three words. Not enough
// room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D5A4);

template <class M> void d3_SetStencilFunc(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1D5A4);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 12, (uint32_t)ctx->gpr[6]);
    M::w32(cur, 0x000C0330u);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur + 8, (uint32_t)ctx->gpr[5]);
}
template void d3_SetStencilFunc<MemDirect>(ppu_context*);
template void d3_SetStencilFunc<MemOverlay>(ppu_context*);
