// D3FN 0047F0C4 InterpGroupActor ret=r3 state=wip
// UInterpGroupInst slot 0x124: its actor (0x40), or 0 when there is none or bit 27 of the actor's 0xAC is set.
#include "cpu/decomp.h"

template <class M> void d3_InterpGroupActor(ppu_context* ctx)
{
    const uint32_t a = M::r32((uint32_t)ctx->gpr[3] + 0x40);
    ctx->gpr[3] = a && !(M::r32(a + 0xAC) >> 27 & 1) ? a : 0;
}
template void d3_InterpGroupActor<MemDirect>(ppu_context*);
template void d3_InterpGroupActor<MemOverlay>(ppu_context*);
