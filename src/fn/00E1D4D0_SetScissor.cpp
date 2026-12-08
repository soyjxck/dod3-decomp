// D3FN 00E1D4D0 SetScissor ret=none state=wip
// cellGcmSetScissor (context, x, y, w, h): method 0x8C0 with two words, x | w << 16 and y | h << 16. Not enough room
// before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1D4D0);

template <class M> void d3_SetScissor(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 12)) return D3_LIFTED(M, ctx, 00E1D4D0);
    const uint32_t x = (uint32_t)ctx->gpr[4], y = (uint32_t)ctx->gpr[5], w = (uint32_t)ctx->gpr[6], h = (uint32_t)ctx->gpr[7];
    M::w32(cur + 8, (y & 0xFFFF) | h << 16);
    M::w32(c + gcm::kCurrent, cur + 12);
    M::w32(cur, 0x000808C0);
    M::w32(cur + 4, (x & 0xFFFF) | w << 16);
}
template void d3_SetScissor<MemDirect>(ppu_context*);
template void d3_SetScissor<MemOverlay>(ppu_context*);
