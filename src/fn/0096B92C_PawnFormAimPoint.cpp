// D3FN 0096B92C PawnFormAimPoint ret=none state=wip
// ASqex03GamePawn slot 0x9B8 (out, pawn): the point at 0x58C when flag 0x20000 of 0x520 is set and the current form's
// entry (0x460 -> 0x398 -> 0xC8, 196 bytes by the byte 0x455) has no byte above 0 at 0x8C; else its location (0x54).
#include "cpu/decomp.h"

template <class M> void d3_PawnFormAimPoint(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    uint32_t src = p + 0x54;
    if (M::r32(p + 0x520) >> 17 & 1) {
        const uint32_t form = M::r32(M::r32(M::r32(p + 0x460) + 0x398) + 0xC8) + (uint32_t)M::r8(p + 0x455) * 196u;
        if (!((int32_t)M::r8(form + 0x8C) > 0)) src = p + 0x58C;
    }
    for (uint32_t k = 0; k < 12; k += 4) d3_wf<M>(o + k, d3_rf<M>(src + k));
}
template void d3_PawnFormAimPoint<MemDirect>(ppu_context*);
template void d3_PawnFormAimPoint<MemOverlay>(ppu_context*);
