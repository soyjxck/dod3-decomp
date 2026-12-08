// D3FN 00E1CAC4 GcmMethod1800One ret=none state=wip
// A one-word GCM state (context, b) (1 caller): method 0x1800 with 1 << 24 | b << 4, the 00E1E38C form with 1. Not
// enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1CAC4);

template <class M> void d3_GcmMethod1800One(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1CAC4);
    M::w32(cur + 4, ((uint32_t)ctx->gpr[4] << 4 & 0xFFFFFFF0u) | 0x01000000u);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur, 0x00041800u);
}
template void d3_GcmMethod1800One<MemDirect>(ppu_context*);
template void d3_GcmMethod1800One<MemOverlay>(ppu_context*);
