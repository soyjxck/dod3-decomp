// D3FN 0098094C PawnGuardBit ret=r3 state=wip
// ASqex03GamePawn slot 0xAB8: bit 30 of 0x13CC when 0x13C4 is set and the class data's (0x460) 0x47C has bit 9 or
// bit 10; else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnGuardBit(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    if (!M::r32(p + 0x13C4)) return;
    const uint32_t w = M::r32(M::r32(p + 0x460) + 0x47C);
    if ((w >> 9 & 1) || (w >> 10 & 1)) ctx->gpr[3] = M::r32(p + 0x13CC) >> 30 & 1;
}
template void d3_PawnGuardBit<MemDirect>(ppu_context*);
template void d3_PawnGuardBit<MemOverlay>(ppu_context*);
