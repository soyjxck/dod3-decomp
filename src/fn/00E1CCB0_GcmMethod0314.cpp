// D3FN 00E1CCB0 GcmMethod0314 ret=none state=wip
// A two-word GCM state (context, a, b, c, d) (3 callers): method 0x314 with a | c << 16 and b | d << 16 (halves
// masked as the original's). Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1CCB0);

template <class M> void d3_GcmMethod0314(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 12)) return D3_LIFTED(M, ctx, 00E1CCB0);
    const uint32_t a = (uint32_t)ctx->gpr[4], b = (uint32_t)ctx->gpr[5];
    const uint32_t cc = (uint32_t)ctx->gpr[6], d = (uint32_t)ctx->gpr[7];
    M::w32(cur + 8, (b & 0xFFFF) | d << 16);
    M::w32(c + gcm::kCurrent, cur + 12);
    M::w32(cur, 0x00080314u);
    M::w32(cur + 4, (a & 0xFFFF) | cc << 16);
}
template void d3_GcmMethod0314<MemDirect>(ppu_context*);
template void d3_GcmMethod0314<MemOverlay>(ppu_context*);
