// D3FN 00E1CD84 SetClearSurface ret=none state=wip
// cellGcmSetClearSurface (context, mask) (4 callers): method 0x1D94 with the mask, then 0x100 (no operation) with 0.
// Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1CD84);

template <class M> void d3_SetClearSurface(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1CD84);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00041D94u);
    M::w32(cur + 12, 0);
    M::w32(cur + 8, 0x00040100u);
}
template void d3_SetClearSurface<MemDirect>(ppu_context*);
template void d3_SetClearSurface<MemOverlay>(ppu_context*);
