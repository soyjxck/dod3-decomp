// D3FN 00E1D3A8 GcmMethod1828 ret=none state=wip
// A one-word GCM state (context, value) (3 callers): method 0x1828. Not enough room before the buffer's end: the
// lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D3A8);

template <class M> void d3_GcmMethod1828(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1D3A8);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00041828);
}
template void d3_GcmMethod1828<MemDirect>(ppu_context*);
template void d3_GcmMethod1828<MemOverlay>(ppu_context*);
