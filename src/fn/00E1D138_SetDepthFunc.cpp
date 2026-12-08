// D3FN 00E1D138 SetDepthFunc ret=none state=wip
// cellGcmSetDepthFunc (context, function) (2 callers): method 0xA6C with one word. Not enough room before the buffer's
// end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D138);

template <class M> void d3_SetDepthFunc(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1D138);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00040A6C);
}
template void d3_SetDepthFunc<MemDirect>(ppu_context*);
template void d3_SetDepthFunc<MemOverlay>(ppu_context*);
