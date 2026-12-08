// D3FN 00F5FCDC ActorFlagTest ret=r3 state=wip
// AActor slot 0xD8 (225 classes): 1 when the object's flags (the 64-bit word at 8) have 0x40 (its base slot, 000CC6EC,
// a leaf, done here) and bit 27 of 0xAC is clear; else 0.
#include "cpu/decomp.h"

template <class M> void d3_ActorFlagTest(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (M::r32(s + 0xC) & 0x40) && !(M::r32(s + 0xAC) >> 27 & 1) ? 1 : 0;
}
template void d3_ActorFlagTest<MemDirect>(ppu_context*);
template void d3_ActorFlagTest<MemOverlay>(ppu_context*);
