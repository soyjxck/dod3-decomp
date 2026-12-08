// D3FN 001872D4 OwnerFlag17NotFlag20 ret=r3 state=wip
// (slot 0x48 of vtable 0163A2A8): 1 when its owner (0xA8) has bit 17 of 0x628 and not bit 20 of 0x624; else 0.
#include "cpu/decomp.h"

template <class M> void d3_OwnerFlag17NotFlag20(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0xA8);
    ctx->gpr[3] = (M::r32(o + 0x628) >> 17 & 1) && !(M::r32(o + 0x624) >> 20 & 1) ? 1 : 0;
}
template void d3_OwnerFlag17NotFlag20<MemDirect>(ppu_context*);
template void d3_OwnerFlag17NotFlag20<MemOverlay>(ppu_context*);
