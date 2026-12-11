// D3FN 006AFA0C CopyVector4C0 ret=f1
// (out, object): the four floats at the object's 0xC0.
// f1 is left with the last of them, as the original leaves it.
#include "cpu/decomp.h"

template <class M> void d3_CopyVector4C0(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    for (uint32_t k = 0; k < 16; k += 4) M::w32(out + k, M::r32(o + 0xC0 + k));
    ctx->fpr[1] = (double)d3_rf<M>(o + 0xCC);
}
template void d3_CopyVector4C0<MemDirect>(ppu_context*);
template void d3_CopyVector4C0<MemOverlay>(ppu_context*);
