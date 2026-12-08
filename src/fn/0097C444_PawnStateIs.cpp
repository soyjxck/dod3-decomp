// D3FN 0097C444 PawnStateIs ret=r3 state=wip
// ASqex03GamePawn (pawn, state): 1 when the state byte at 0x1074 is the given one (its low byte), else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnStateIs(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r8(p + 0x1074) == ((uint32_t)ctx->gpr[4] & 0xFF) ? 1 : 0;
}
template void d3_PawnStateIs<MemDirect>(ppu_context*);
template void d3_PawnStateIs<MemOverlay>(ppu_context*);
