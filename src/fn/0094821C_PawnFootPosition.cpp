// D3FN 0094821C PawnFootPosition ret=f1
// ASqex03GamePawn slot 0x718 (out, pawn, lowered): its location (0x54) with z lowered by its base's height (0x388,
// 0x1D8) and, when `lowered`, by the current form's offset (0x460 -> 0x398 -> 0xC8, entry byte 0x455 of 196 bytes, 0x6C).
#include "cpu/decomp.h"

template <class M> void d3_PawnFootPosition(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    float z = d3_rf<M>(p + 0x5C);
    const float x = d3_rf<M>(p + 0x54), y = d3_rf<M>(p + 0x58);
    if (const uint32_t b = M::r32(p + 0x388)) z = z - d3_rf<M>(b + 0x1D8);
    if ((uint32_t)ctx->gpr[5]) {
        const uint32_t forms = M::r32(M::r32(M::r32(p + 0x460) + 0x398) + 0xC8);
        z = z - d3_rf<M>(forms + (uint32_t)M::r8(p + 0x455) * 196u + 0x6C);
    }
    d3_wf<M>(out, x);
    d3_wf<M>(out + 4, y);
    d3_wf<M>(out + 8, z);
    ctx->fpr[1] = (double)z;   // f1: the z stored, as the original leaves it
}
template void d3_PawnFootPosition<MemDirect>(ppu_context*);
template void d3_PawnFootPosition<MemOverlay>(ppu_context*);
