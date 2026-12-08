// D3FN 0016D828 PrimitiveViewAllowed ret=r3 state=wip
// (primitive's scene info, view): may the primitive be drawn in this view? Not when its flags at 0x74 have the top bit;
// not when limited to (bit 28) the views listed at 0x78 (count 0x7C) and this view (its key at 0x14) is not one of them,
// nor when hidden from (bit 27) the listed ones and it is. Otherwise 1. (0016D6E4 without the distance test.)
#include "cpu/decomp.h"

template <class M> void d3_PrimitiveViewAllowed(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4];
    const uint32_t own = M::r32(self + 0x74);
    ctx->gpr[3] = 0;
    if (own >> 31) return;
    const uint32_t data = M::r32(self + 0x78), end = data + (M::r32(self + 0x7C) << 2);
    bool listed = false;
    if (data < end) {
        const uint32_t key = M::r32(view + 0x14);
        for (uint32_t p = data; p < end; p += 4)
            if (M::r32(p) == key) {
                listed = true;
                break;
            }
    }
    if ((own >> 28 & 1) && !listed) return;
    if ((own >> 27 & 1) && listed) return;
    ctx->gpr[3] = 1;
}
template void d3_PrimitiveViewAllowed<MemDirect>(ppu_context*);
template void d3_PrimitiveViewAllowed<MemOverlay>(ppu_context*);
