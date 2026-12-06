// D3FN 00E1F2B4 VertexArray ret=none unused=r3 depth=1
// cellGcmSetVertexDataArray(context, attribute, frequency, stride, size, type, location, offset).
#include "d3/gcm.h"

D3_LIFTED_DECL(00E1F2B4);

template <class M> void d3_VertexArray(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], at = M::r32(c + gcm::kCurrent), a = (uint32_t)ctx->gpr[4] << 2 & 0x3FC;
    if (!gcm::room<M>(c, at, 16)) return D3_LIFTED(M, ctx, 00E1F2B4);
    M::w32(at, 0x00040000 | (a + 0x1740));
    M::w32(at + 4, (uint32_t)ctx->gpr[5] << 16 | ((uint32_t)ctx->gpr[6] & 0xFF) << 8 | ((uint32_t)ctx->gpr[7] & 0xFF) << 4 |
                       ((uint32_t)ctx->gpr[8] & 0xFF));
    M::w32(at + 8, 0x00040000 | (a + 0x1680));
    M::w32(at + 12, (uint32_t)ctx->gpr[9] << 31 | (uint32_t)ctx->gpr[10]);
    M::w32(c + gcm::kCurrent, at + 16);
}
template void d3_VertexArray<MemDirect>(ppu_context*);
template void d3_VertexArray<MemOverlay>(ppu_context*);
