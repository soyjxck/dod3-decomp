// D3FN 0069C650 ReflectionTexture ret=r3 state=wip
// UImageBasedReflectionComponent slot 0x2B4 (component, index, set): its own texture `index` (0x1D8, count 0x1DC)
// when set; else from the shared sets (0x1EC: list 0x3C, count 0x40) set `set`'s 64-byte entries (0xE4, count 0xE8)
// the first whose index (0x2C) is `index`, its word at 0; else 0.
#include "cpu/decomp.h"

template <class M> void d3_ReflectionTexture(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], i = (uint32_t)ctx->gpr[4], j = (uint32_t)ctx->gpr[5];
    if ((int32_t)i < (int32_t)M::r32(s + 0x1DC))
        if (const uint32_t t = M::r32(M::r32(s + 0x1D8) + (i << 2))) {
            ctx->gpr[3] = t;
            return;
        }
    ctx->gpr[3] = 0;
    const uint32_t o = M::r32(s + 0x1EC);
    if (!o || !((int32_t)j < (int32_t)M::r32(o + 0x40))) return;
    const uint32_t set = M::r32(M::r32(o + 0x3C) + (j << 2));
    for (int32_t k = 0; k < (int32_t)M::r32(set + 0xE8); k++) {
        const uint32_t e = M::r32(set + 0xE4) + (uint32_t)k * 64u;
        if (M::r32(e + 0x2C) == i) {
            ctx->gpr[3] = M::r32(e);
            return;
        }
    }
}
template void d3_ReflectionTexture<MemDirect>(ppu_context*);
template void d3_ReflectionTexture<MemOverlay>(ppu_context*);
