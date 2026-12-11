// D3FN 01048968 VectorIsZero ret=r3,f1
// (vector): 1 when all three floats equal the constant at 0008B6F0 (0), else 0 (a NaN is not equal).
#include "cpu/decomp.h"

template <class M> void d3_VectorIsZero(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[3];
    const float z = d3_rf<M>(0x0008B6F0);
    ctx->gpr[3] = d3_rf<M>(v) == z && d3_rf<M>(v + 4) == z && d3_rf<M>(v + 8) == z ? 1 : 0;
    // Called through pointers, so hand back what the original leaves in f1 on every path: the 0 it compares with.
    ctx->fpr[1] = z;
}
template void d3_VectorIsZero<MemDirect>(ppu_context*);
template void d3_VectorIsZero<MemOverlay>(ppu_context*);
