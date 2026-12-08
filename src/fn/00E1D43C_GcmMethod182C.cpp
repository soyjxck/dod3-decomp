// D3FN 00E1D43C GcmMethod182C ret=none state=wip
// A one-word GCM state (context, value) (3 callers): method 0x182C. Not enough room before the buffer's end: the
// lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D43C);

template <class M> void d3_GcmMethod182C(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1D43C);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x0004182Cu);
}
template void d3_GcmMethod182C<MemDirect>(ppu_context*);
template void d3_GcmMethod182C<MemOverlay>(ppu_context*);
