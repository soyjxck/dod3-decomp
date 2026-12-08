// D3FN 00817A2C LinkedWord1C ret=r3 state=wip
// (object): the word at 0x1C of the object at 0x40, or 0 when there is none.
#include "cpu/decomp.h"

template <class M> void d3_LinkedWord1C(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x40);
    ctx->gpr[3] = o ? M::r32(o + 0x1C) : 0;
}
template void d3_LinkedWord1C<MemDirect>(ppu_context*);
template void d3_LinkedWord1C<MemOverlay>(ppu_context*);
