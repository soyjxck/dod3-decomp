// D3FN 00E1D260 GcmMethod1834 ret=none state=wip
// A one-word GCM state (context, value) (3 callers): method 0x1834. Not enough room before the buffer's end: the
// lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D260);

template <class M> void d3_GcmMethod1834(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1D260);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00041834u);
}
template void d3_GcmMethod1834<MemDirect>(ppu_context*);
template void d3_GcmMethod1834<MemOverlay>(ppu_context*);
