// D3FN 00E1DCA8 SetDepthTestEnable ret=none state=wip
// cellGcmSetDepthTestEnable (context, enable) (5 callers): method 0xA74 with one word. Not enough room before the buffer's end: the
// lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1DCA8);

template <class M> void d3_SetDepthTestEnable(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1DCA8);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00040A74);
}
template void d3_SetDepthTestEnable<MemDirect>(ppu_context*);
template void d3_SetDepthTestEnable<MemOverlay>(ppu_context*);
