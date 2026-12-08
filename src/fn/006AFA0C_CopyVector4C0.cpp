// D3FN 006AFA0C CopyVector4C0 ret=none state=wip
// (out, object): the four floats at the object's 0xC0.
#include "cpu/decomp.h"

template <class M> void d3_CopyVector4C0(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    for (uint32_t k = 0; k < 16; k += 4) M::w32(out + k, M::r32(o + 0xC0 + k));
}
template void d3_CopyVector4C0<MemDirect>(ppu_context*);
template void d3_CopyVector4C0<MemOverlay>(ppu_context*);
