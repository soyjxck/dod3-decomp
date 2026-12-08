// D3FN 00638B50 ComponentOwnerWord ret=r3 state=wip
// UArrowComponent slot 0x21C (118 classes): the word at 0x60 of the object at 0x150, or 0 when there is none.
#include "cpu/decomp.h"

template <class M> void d3_ComponentOwnerWord(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x150);
    ctx->gpr[3] = o ? M::r32(o + 0x60) : 0;
}
template void d3_ComponentOwnerWord<MemDirect>(ppu_context*);
template void d3_ComponentOwnerWord<MemOverlay>(ppu_context*);
