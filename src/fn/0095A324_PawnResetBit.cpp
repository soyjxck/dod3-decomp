// D3FN 0095A324 PawnResetBit ret=none state=wip
// ASqex03GamePawn (pawn): the float at 0x13B4 set to 1, and bit 0x00800000 of the flags at 0x12B0 cleared.
#include "cpu/decomp.h"

template <class M> void d3_PawnResetBit(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(p + 0x12B0) & ~0x00800000u;
    M::w32(p + 0x13B4, 0x3F800000u);
    M::w32(p + 0x12B0, w);
}
template void d3_PawnResetBit<MemDirect>(ppu_context*);
template void d3_PawnResetBit<MemOverlay>(ppu_context*);
