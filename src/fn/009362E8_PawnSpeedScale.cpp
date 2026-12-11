// D3FN 009362E8 PawnSpeedScale ret=r3,f1
// ASqex03GamePawn slot 0x57C: the current state's (index 0x60C into the words at 0x604) float at 0xC4 times the
// constant at 009362E4; the constant at 009362E0 when there is no state.
#include "cpu/decomp.h"

template <class M> void d3_PawnSpeedScale(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t s = M::r32(p + (M::r32(p + 0x60C) << 2) + 0x604);
    ctx->fpr[1] = (double)(s ? d3_rf<M>(s + 0xC4) * d3_rf<M>(0x009362E4) : d3_rf<M>(0x009362E0));
    ctx->gpr[3] = 0x009362E0;   // r3: the constants' address, as the original leaves it
}
template void d3_PawnSpeedScale<MemDirect>(ppu_context*);
template void d3_PawnSpeedScale<MemOverlay>(ppu_context*);
