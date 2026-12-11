// D3FN 001B3844 LightReachesBounds ret=r3,f1
// UDominantPointLightComponent slot 0x160 (light, bounds): 1 when the squared distance from the light (0xD0) to the
// bounds' origin is at most (light radius 0x16C + bounds radius 0x18) squared, else 0 (NaN gives 0). f1 is left
// holding that squared distance (single).
#include "d3/vec3_exact.h"

template <class M> void d3_LightReachesBounds(ppu_context* ctx)
{
    const uint32_t l = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4];
    const float dy = d3_rf<M>(b + 4) - d3_rf<M>(l + 0xD4), dx = d3_rf<M>(b) - d3_rf<M>(l + 0xD0);
    const float dz = d3_rf<M>(b + 8) - d3_rf<M>(l + 0xD8), r = d3_rf<M>(l + 0x16C) + d3_rf<M>(b + 0x18);
    const float d2 = d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy));
    ctx->gpr[3] = d2 <= r * r ? 1 : 0;
    ctx->fpr[1] = (double)d2;
}
template void d3_LightReachesBounds<MemDirect>(ppu_context*);
template void d3_LightReachesBounds<MemOverlay>(ppu_context*);
