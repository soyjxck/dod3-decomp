// D3FN 00705868 BoundsLargeEnough ret=r3 unused=f1
// (a, b, c): 1 when a's factor (8) is above 0 and c's radius (0x18) squared exceeds factor * |c - b's point (0x370)|^2 *
// b's scale (0x4F0) squared; 0 otherwise (a NaN factor or product passes, as the original's compares let it).
#include "d3/vec3_exact.h"

using d3v::fma1;

template <class M> void d3_BoundsLargeEnough(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4], c = (uint32_t)ctx->gpr[5];
    const float dy = d3_rf<M>(c + 4) - d3_rf<M>(b + 0x374), dx = d3_rf<M>(c) - d3_rf<M>(b + 0x370);
    const float dz = d3_rf<M>(c + 8) - d3_rf<M>(b + 0x378), f = d3_rf<M>(a + 8);
    const float d2 = fma1(dz, dz, fma1(dx, dx, dy * dy));
    if (f <= d3_rf<M>(0x0008B6F0)) {
        ctx->gpr[3] = 0;
        return;
    }
    const float s = d3_rf<M>(b + 0x4F0), r = d3_rf<M>(c + 0x18);
    ctx->gpr[3] = r * r <= f * d2 * (s * s) ? 0 : 1;
}
template void d3_BoundsLargeEnough<MemDirect>(ppu_context*);
template void d3_BoundsLargeEnough<MemOverlay>(ppu_context*);
