// D3FN 006E851C ApplyLightSettings ret=r3,f1
// (slot 0x8 of vtable 016CB720) (command): onto its target (4): flag 0x40000 of 0x144 from the byte at 0xC, 0x198 and
// 0x1AC from the floats at 0x10 and 0x14; returns the command's size, 24.
// f1 is left with the float at 0x14 when there is a target, else untouched, as the original leaves it.
#include "cpu/decomp.h"

template <class M> void d3_ApplyLightSettings(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t o = M::r32(s + 4);
    if (o) {
        const uint32_t w = (M::r32(o + 0x144) & ~0x40000u) | ((uint32_t)M::r8(s + 0xC) & 1) << 18;
        d3_wf<M>(o + 0x198, d3_rf<M>(s + 0x10));
        M::w32(o + 0x144, w);
        const float b = d3_rf<M>(s + 0x14);
        d3_wf<M>(M::r32(s + 4) + 0x1AC, b);
        ctx->fpr[1] = b;
    }
    ctx->gpr[3] = 24;
}
template void d3_ApplyLightSettings<MemDirect>(ppu_context*);
template void d3_ApplyLightSettings<MemOverlay>(ppu_context*);
