// D3FN 0095B660 PawnKindValue ret=r3 state=wip
// ASqex03GamePawn slot 0x8DC (pawn, kind): kind 0 the word at 0x2A74 (sign-extended), kind 1 flag 0x10000000 of
// 0x528, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnKindValue(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], k = (uint32_t)ctx->gpr[4] & 0xFF;
    if (k == 0) ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)M::r32(p + 0x2A74);
    else ctx->gpr[3] = k == 1 ? (M::r32(p + 0x528) >> 28 & 1) : 0;
}
template void d3_PawnKindValue<MemDirect>(ppu_context*);
template void d3_PawnKindValue<MemOverlay>(ppu_context*);
