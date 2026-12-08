// D3FN 0042E110 FirstElementOrNull ret=r3 state=wip
// (array holder) (4 callers): the first word of the array at 0xA0 when its count (0xA4) is set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_FirstElementOrNull(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r32(s + 0xA4) ? M::r32(M::r32(s + 0xA0)) : 0;
}
template void d3_FirstElementOrNull<MemDirect>(ppu_context*);
template void d3_FirstElementOrNull<MemOverlay>(ppu_context*);
