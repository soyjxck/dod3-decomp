// D3FN 00607548 TransformPoint4 ret=none unused=f1
// (out, view, point): the point (w = 1) times the view's 4x4 matrix at 0x270: out[i] = z*m[2][i] + (x*m[0][i] +
// y*m[1][i]) + m[3][i], the two inner steps fused. (UCanvas::execProject and 14 more callers.)
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
}

template <class M> void d3_TransformPoint4(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4], v = (uint32_t)ctx->gpr[5];
    const float x = d3_rf<M>(v), y = d3_rf<M>(v + 4), z = d3_rf<M>(v + 8);
    const uint32_t m = view + 0x270;
    for (uint32_t i = 0; i < 4; i++) {
        const float r = fma1(z, d3_rf<M>(m + 32 + 4 * i), fma1(x, d3_rf<M>(m + 4 * i), y * d3_rf<M>(m + 16 + 4 * i)));
        d3_wf<M>(out + 4 * i, r + d3_rf<M>(m + 48 + 4 * i));
    }
}
template void d3_TransformPoint4<MemDirect>(ppu_context*);
template void d3_TransformPoint4<MemOverlay>(ppu_context*);
