// D3FN 0092DBE0 AnyEffectReady ret=r3 state=wip
// USqex03AnimNotifyPlayParticleEffect slot (notify): 1 with 0x3C set or any 12-byte entry of the array at 0xA8
// (count 0xAC) with its 8 set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_AnyEffectReady(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0x3C)) {
        ctx->gpr[3] = 1;
        return;
    }
    const int32_t n = (int32_t)M::r32(s + 0xAC);
    const uint32_t d = M::r32(s + 0xA8);
    ctx->gpr[3] = 0;
    for (int32_t i = 0; i < n; i++)
        if (M::r32(d + (uint32_t)i * 12u + 8)) {
            ctx->gpr[3] = 1;
            return;
        }
}
template void d3_AnyEffectReady<MemDirect>(ppu_context*);
template void d3_AnyEffectReady<MemOverlay>(ppu_context*);
