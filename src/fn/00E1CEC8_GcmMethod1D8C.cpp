// D3FN 00E1CEC8 GcmMethod1D8C ret=none state=wip
// A one-word GCM state (context, value) (1 caller): method 0x1D8C with the value. Not enough room before the
// buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1CEC8);

template <class M> void d3_GcmMethod1D8C(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1CEC8);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x00041D8Cu);
}
template void d3_GcmMethod1D8C<MemDirect>(ppu_context*);
template void d3_GcmMethod1D8C<MemOverlay>(ppu_context*);
