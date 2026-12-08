// D3FN 00187328 OverrideOrOwnerFlag ret=r3 state=wip
// (slot 0xCC of vtable 0163A2A8): its word at 0xA4 when 0xA0 is set and 0x9C is 1; else bit 16 of its owner's (0xA8)
// 0x628.
#include "cpu/decomp.h"

template <class M> void d3_OverrideOrOwnerFlag(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0xA0) && M::r32(s + 0x9C) == 1) {
        ctx->gpr[3] = M::r32(s + 0xA4);
        return;
    }
    ctx->gpr[3] = M::r32(M::r32(s + 0xA8) + 0x628) >> 16 & 1;
}
template void d3_OverrideOrOwnerFlag<MemDirect>(ppu_context*);
template void d3_OverrideOrOwnerFlag<MemOverlay>(ppu_context*);
