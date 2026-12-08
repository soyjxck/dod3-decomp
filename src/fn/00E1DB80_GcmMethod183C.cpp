// D3FN 00E1DB80 GcmMethod183C ret=none state=wip
// A one-word GCM state (context, value) (4 callers): method 0x183C. Not enough room before the buffer's end: the
// lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1DB80);

template <class M> void d3_GcmMethod183C(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1DB80);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4]);
    M::w32(cur, 0x0004183Cu);
}
template void d3_GcmMethod183C<MemDirect>(ppu_context*);
template void d3_GcmMethod183C<MemOverlay>(ppu_context*);
