// D3FN 009693CC PawnAimPoint ret=none state=wip
// ASqex03GamePawn slot 0x95C (pawn, out): the three words at 0xF98 when bit 19 of the flags at 0x844 is set, else
// those at 0x92C.
#include "cpu/decomp.h"

template <class M> void d3_PawnAimPoint(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const uint32_t from = p + (M::r32(p + 0x844) >> 19 & 1 ? 0xF98 : 0x92C);
    for (uint32_t k = 0; k < 12; k += 4) M::w32(o + k, M::r32(from + k));
}
template void d3_PawnAimPoint<MemDirect>(ppu_context*);
template void d3_PawnAimPoint<MemOverlay>(ppu_context*);
