// D3FN 00187048 OwnerFlag20Blendable ret=r3 state=wip
// (slot 0x38 of vtable 0163A2A8): 1 when its owner (0xA8) has bit 20 of 0x624 set and a kind (byte 0x3CC) other than
// 0, 1, 6 and 8; else 0.
#include "cpu/decomp.h"

template <class M> void d3_OwnerFlag20Blendable(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0xA8);
    if (!(M::r32(o + 0x624) >> 20 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t k = M::r8(o + 0x3CC);
    ctx->gpr[3] = k == 0 || k == 1 || k == 6 || k == 8 ? 0 : 1;
}
template void d3_OwnerFlag20Blendable<MemDirect>(ppu_context*);
template void d3_OwnerFlag20Blendable<MemOverlay>(ppu_context*);
