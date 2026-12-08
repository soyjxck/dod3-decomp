// D3FN 0093A18C PawnCanAct2 ret=r3 state=wip
// ASqex03GamePawn slot 0x63C: 1 when its action's (0x5EC) flags at 0x144 have bit 28 and bit 16 of 0x2ADC is clear;
// else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnCanAct2(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (M::r32(M::r32(p + 0x5EC) + 0x144) >> 28 & 1) && !(M::r32(p + 0x2ADC) >> 16 & 1) ? 1 : 0;
}
template void d3_PawnCanAct2<MemDirect>(ppu_context*);
template void d3_PawnCanAct2<MemOverlay>(ppu_context*);
