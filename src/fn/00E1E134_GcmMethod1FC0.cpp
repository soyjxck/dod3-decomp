// D3FN 00E1E134 GcmMethod1FC0 ret=none state=wip
// A one-halfword GCM state (context, value) (6 callers): method 0x1FC0 with value & 0xFFFF. Not enough room before the
// buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1E134);

template <class M> void d3_GcmMethod1FC0(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1E134);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4] & 0xFFFF);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur, 0x00041FC0);
}
template void d3_GcmMethod1FC0<MemDirect>(ppu_context*);
template void d3_GcmMethod1FC0<MemOverlay>(ppu_context*);
