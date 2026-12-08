// D3FN 00E1E070 InvalidateVertexCache ret=none state=wip
// cellGcmSetInvalidateVertexCache (context) (2 callers): methods 0x1710 and three 0x1714, each with 0. Not enough room
// before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1E070);

template <class M> void d3_InvalidateVertexCache(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 32)) return D3_LIFTED(M, ctx, 00E1E070);
    M::w32(cur, 0x00041710);
    M::w32(cur + 4, 0);
    for (uint32_t k = 8; k < 32; k += 8) {
        M::w32(cur + k, 0x00041714);
        M::w32(cur + k + 4, 0);
    }
    M::w32(c + gcm::kCurrent, cur + 32);
}
template void d3_InvalidateVertexCache<MemDirect>(ppu_context*);
template void d3_InvalidateVertexCache<MemOverlay>(ppu_context*);
