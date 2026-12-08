// D3FN 006E9F88 CountUp ret=r3 state=wip
// (slot 8 of vtable 016CC83C): the counter at 019BD72C up by one; returns 4.
#include "cpu/decomp.h"

template <class M> void d3_CountUp(ppu_context* ctx)
{
    M::w32(0x019BD72C, M::r32(0x019BD72C) + 1);
    ctx->gpr[3] = 4;
}
template void d3_CountUp<MemDirect>(ppu_context*);
template void d3_CountUp<MemOverlay>(ppu_context*);
