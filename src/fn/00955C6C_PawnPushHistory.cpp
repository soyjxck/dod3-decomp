// D3FN 00955C6C PawnPushHistory ret=f1
// ASqex03GamePawn slot 0x7C0 (pawn, vector): four three-deep histories shifted by one, oldest dropped: location
// (0x54 -> 0x1170), rotation (0x60 -> 0x1194), the vector at 0x538 (-> 0x11B8), and the given vector (-> 0x11DC),
// the given vector read last as in the original. Raw block copies (slower word by word on arm64: 145 to 154 ns).
#include "cpu/decomp.h"

template <class M> void d3_PawnPushHistory(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const auto push = [&](uint32_t hist, uint32_t from) {
        M::move(hist + 12, hist, 24);   // raw copies: the words keep their byte order, no swaps
        M::move(hist, from, 12);
    };
    push(p + 0x1170, p + 0x54);
    push(p + 0x1194, p + 0x60);
    push(p + 0x11B8, p + 0x538);
    push(p + 0x11DC, v);
    ctx->fpr[1] = (double)d3_rf<M>(p + 0x11E4);   // f1: the given vector's z as stored, as the original leaves it
}
template void d3_PawnPushHistory<MemDirect>(ppu_context*);
template void d3_PawnPushHistory<MemOverlay>(ppu_context*);
