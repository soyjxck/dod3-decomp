// D3FN 00E1DDD0 SetTwoSidedStencilTestEnable ret=none state=wip
// cellGcmSetTwoSidedStencilTestEnable (context, enable) (2 callers): method 0x348 with the value. Not enough room before the buffer's end: the lifted body,
// callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1DDD0);

template <class M> void d3_SetTwoSidedStencilTestEnable(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1DDD0);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00040348u);
}
template void d3_SetTwoSidedStencilTestEnable<MemDirect>(ppu_context*);
template void d3_SetTwoSidedStencilTestEnable<MemOverlay>(ppu_context*);
