// D3FN 00959864 PawnEntryCountPositive ret=r3 state=wip
// ASqex03GamePawn slot 0x870 (pawn, index): 1 when the 12-byte entry `index` of its table at 0x620 has a count (4)
// above 0, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnEntryCountPositive(ppu_context* ctx)
{
    const uint32_t e = M::r32((uint32_t)ctx->gpr[3] + 0x620) + (uint32_t)ctx->gpr[4] * 12u;
    ctx->gpr[3] = (int32_t)M::r32(e + 4) > 0 ? 1 : 0;
}
template void d3_PawnEntryCountPositive<MemDirect>(ppu_context*);
template void d3_PawnEntryCountPositive<MemOverlay>(ppu_context*);
