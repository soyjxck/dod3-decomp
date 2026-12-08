// D3FN 00196A88 CylinderBounds ret=none state=wip
// UCylinderComponent slot 0x174 (UpdateBounds): origin = the translation at 0xC0, box extent = (radius, radius,
// height) (0x1DC, 0x1D8), sphere radius = sqrt(r*r + r*r + h*h) in the original's fused steps; to the bounds at 0x5C.
#include "d3/vec3_exact.h"
#include <math.h>

using d3v::fma1;

template <class M> void d3_CylinderBounds(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const float r = d3_rf<M>(c + 0x1DC), h = d3_rf<M>(c + 0x1D8);
    float s = r * r;
    for (uint32_t k = 0; k < 12; k += 4) M::w32(c + 0x5C + k, M::r32(c + 0xC0 + k));
    d3_wf<M>(c + 0x68, r);
    s = fma1(r, r, s);
    d3_wf<M>(c + 0x6C, r);
    d3_wf<M>(c + 0x70, h);
    s = fma1(h, h, s);
    d3_wf<M>(c + 0x74, sqrtf(s));
}
template void d3_CylinderBounds<MemDirect>(ppu_context*);
template void d3_CylinderBounds<MemOverlay>(ppu_context*);
