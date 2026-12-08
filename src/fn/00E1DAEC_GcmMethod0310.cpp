// D3FN 00E1DAEC GcmMethod0310 ret=none state=wip
// A one-word GCM state (context, value) (3 callers): method 0x310 with the value. Not enough room before the
// buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1DAEC);

template <class M> void d3_GcmMethod0310(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1DAEC);
    const uint32_t v = (uint32_t)ctx->gpr[4];
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, v);
    M::w32(cur, 0x00040310u);
}
template void d3_GcmMethod0310<MemDirect>(ppu_context*);
template void d3_GcmMethod0310<MemOverlay>(ppu_context*);
