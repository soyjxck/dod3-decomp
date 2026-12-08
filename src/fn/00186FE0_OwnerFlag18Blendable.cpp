// D3FN 00186FE0 OwnerFlag18Blendable ret=r3 state=wip
// (slot 0x2C of vtable 0163A2A8): as slot 0x38 (00187048) for bit 18 of the owner's 0x624.
#include "cpu/decomp.h"

template <class M> void d3_OwnerFlag18Blendable(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0xA8);
    if (!(M::r32(o + 0x624) >> 18 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t k = M::r8(o + 0x3CC);
    ctx->gpr[3] = k == 0 || k == 1 || k == 6 || k == 8 ? 0 : 1;
}
template void d3_OwnerFlag18Blendable<MemDirect>(ppu_context*);
template void d3_OwnerFlag18Blendable<MemOverlay>(ppu_context*);
