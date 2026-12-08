// D3FN 00E1D8E8 SetBackStencilOp ret=none state=wip
// cellGcmSetBackStencilOp (context, fail, depth fail, depth pass) (2 callers): method 0x35C with three words. Not
// enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D8E8);

template <class M> void d3_SetBackStencilOp(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1D8E8);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 12, (uint32_t)ctx->gpr[6]);
    M::w32(cur, 0x000C035Cu);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur + 8, (uint32_t)ctx->gpr[5]);
}
template void d3_SetBackStencilOp<MemDirect>(ppu_context*);
template void d3_SetBackStencilOp<MemOverlay>(ppu_context*);
