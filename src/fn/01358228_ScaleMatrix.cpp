// D3FN 01358228 ScaleMatrix ret=none unused=f1
// FScaleMatrix (out, &scale) (1 caller): the scale on the diagonal, 1.0 in the last place, zeros elsewhere.
#include "cpu/decomp.h"

template <class M> void d3_ScaleMatrix(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const float x = d3_rf<M>(v), y = d3_rf<M>(v + 4), z = d3_rf<M>(v + 8);
    for (uint32_t k = 0; k < 0x3C; k += 4) M::w32(o + k, 0);
    d3_wf<M>(o, x);
    d3_wf<M>(o + 0x14, y);
    d3_wf<M>(o + 0x28, z);
    M::w32(o + 0x3C, 0x3F800000u);
}
template void d3_ScaleMatrix<MemDirect>(ppu_context*);
template void d3_ScaleMatrix<MemOverlay>(ppu_context*);
