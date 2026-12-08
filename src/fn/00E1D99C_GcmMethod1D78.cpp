// D3FN 00E1D99C GcmMethod1D78 ret=none state=wip
// A one-word GCM state (context, a, b, c) (1 caller): method 0x1D78 with a | b << 4 | c << 8 (shifted halves masked as
// the original's). Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D99C);

template <class M> void d3_GcmMethod1D78(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1D99C);
    const uint32_t v = ((uint32_t)ctx->gpr[5] << 4 & 0xFFFFFFF0u) | (uint32_t)ctx->gpr[4] |
                       ((uint32_t)ctx->gpr[6] << 8 & 0xFFFFFF00u);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur + 4, v);
    M::w32(cur, 0x00041D78u);
}
template void d3_GcmMethod1D78<MemDirect>(ppu_context*);
template void d3_GcmMethod1D78<MemOverlay>(ppu_context*);
