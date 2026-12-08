// D3FN 006C0E04 IsAxisName ret=r3 state=wip
// UPlayerInput slot 0x15C (input): 1 when the name at 0x11C is one of 34 names kept at 01A17590..01A17700 (offsets
// below, as the original compares them), else 0.
#include "cpu/decomp.h"

static const uint16_t kNames[34] = {
    0x7590, 0x7598, 0x75A0, 0x75A8, 0x75F8, 0x7600, 0x75B8, 0x75B0, 0x7608,
    0x7610, 0x7618, 0x7620, 0x7628, 0x7630, 0x7638, 0x7640, 0x7648, 0x7650,
    0x7658, 0x7660, 0x7668, 0x7670, 0x7680, 0x7688, 0x7690, 0x7698, 0x76A0,
    0x76A8, 0x76B0, 0x76B8, 0x76E8, 0x76F0, 0x76F8, 0x7700,
};

template <class M> void d3_IsAxisName(ppu_context* ctx)
{
    const uint64_t n = M::r64((uint32_t)ctx->gpr[3] + 0x11C);
    for (const uint16_t o : kNames)
        if (M::r64(0x01A10000u + o) == n) {
            ctx->gpr[3] = 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_IsAxisName<MemDirect>(ppu_context*);
template void d3_IsAxisName<MemOverlay>(ppu_context*);
