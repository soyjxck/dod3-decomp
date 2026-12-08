// D3FN 00C75A00 CopyQuat1C4 ret=r3 state=wip
// (out, object): the four words at 0x1C4 of the object into out; returns out.
#include "cpu/decomp.h"

template <class M> void d3_CopyQuat1C4(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    for (uint32_t k = 0; k < 16; k += 4) M::w32(out + k, M::r32(o + 0x1C4 + k));
    ctx->gpr[3] = out;
}
template void d3_CopyQuat1C4<MemDirect>(ppu_context*);
template void d3_CopyQuat1C4<MemOverlay>(ppu_context*);
