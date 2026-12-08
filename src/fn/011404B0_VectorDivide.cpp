// D3FN 011404B0 VectorDivide ret=none state=wip
// (out, vector, f1) (5 callers): out = vector * (the constant at 0008C3F0 / f1), the quotient rounded to single once.
#include "cpu/decomp.h"

template <class M> void d3_VectorDivide(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const float r = (float)((double)d3_rf<M>(0x0008C3F0) / ctx->fpr[1]);
    const float x = d3_rf<M>(v) * r, y = d3_rf<M>(v + 4) * r, z = d3_rf<M>(v + 8) * r;
    ctx->fpr[1] = (double)z;
    d3_wf<M>(out, x);
    d3_wf<M>(out + 4, y);
    d3_wf<M>(out + 8, z);
}
template void d3_VectorDivide<MemDirect>(ppu_context*);
template void d3_VectorDivide<MemOverlay>(ppu_context*);
