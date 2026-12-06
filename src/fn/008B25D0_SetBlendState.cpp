// D3FN 008B25D0 SetBlendState ret=r3_64 depth=2
// Set the blend state: whether to blend, the functions and the equations (E1DAEC, E1CCB0 and E1CC04 in the guest), and
// the alpha test, kept for the next draw. One caller (349044) keeps a byte of what r3 holds afterwards.
#include "d3/gcm.h"

D3_LIFTED_DECL(008B25D0);

template <class M> void d3_SetBlendState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 28)) return D3_LIFTED(M, ctx, 008B25D0);
    M::w32(at, 0x00040310);
    M::w32(at + 4, M::r32(s + 8));
    M::w32(at + 8, 0x00080314);
    M::w32(at + 12, M::r16(s + 0xE) | (uint32_t)M::r16(s + 0x1A) << 16);
    M::w32(at + 16, M::r16(s + 0x10) | (uint32_t)M::r16(s + 0x1C) << 16);
    M::w32(at + 20, 0x00040320);
    M::w32(at + 24, M::r16(s + 0xC) | (uint32_t)M::r16(s + 0x18) << 16);
    M::w32(c + gcm::kCurrent, at + 28);
    M::w32(0x01A2A7D0, M::r32(s + 0x20));
    M::w16(0x0199E760, M::r16(s + 0x24));
    M::w8(0x01A2A7D4, M::r8(s + 0x26));
    const uint64_t dirty = M::r64(0x01A2A7E0) | 4;
    M::w64(0x01A2A7E0, dirty);
    ctx->gpr[3] = dirty;
}
template void d3_SetBlendState<MemDirect>(ppu_context*);
template void d3_SetBlendState<MemOverlay>(ppu_context*);
