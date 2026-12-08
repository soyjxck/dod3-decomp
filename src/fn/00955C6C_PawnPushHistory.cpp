// D3FN 00955C6C PawnPushHistory ret=none state=wip
// ASqex03GamePawn slot 0x7C0 (pawn, vector): four three-deep histories shifted by one, oldest dropped: location
// (0x54 -> 0x1170), rotation (0x60 -> 0x1194), the vector at 0x538 (-> 0x11B8), and the given vector (-> 0x11DC),
// the given vector read last as in the original.
#include "cpu/decomp.h"

template <class M> void d3_PawnPushHistory(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const auto push = [&](uint32_t hist, uint32_t from) {
        for (uint32_t k = 0; k < 12; k += 4) M::w32(hist + 24 + k, M::r32(hist + 12 + k));
        for (uint32_t k = 0; k < 12; k += 4) M::w32(hist + 12 + k, M::r32(hist + k));
        for (uint32_t k = 0; k < 12; k += 4) M::w32(hist + k, M::r32(from + k));
    };
    push(p + 0x1170, p + 0x54);
    push(p + 0x1194, p + 0x60);
    push(p + 0x11B8, p + 0x538);
    push(p + 0x11DC, v);
}
template void d3_PawnPushHistory<MemDirect>(ppu_context*);
template void d3_PawnPushHistory<MemOverlay>(ppu_context*);
