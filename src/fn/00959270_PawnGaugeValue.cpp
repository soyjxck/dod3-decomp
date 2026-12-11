// D3FN 00959270 PawnGaugeValue ret=r3,f1
// ASqex03GamePawn slot 0x840: the value at 0x2AAC when the pawn has an action (0x5EC) whose kind (0x114) is 8 to 13
// and the value is above the constant at 001B3914; otherwise the constant at 001B3910.
#include "cpu/decomp.h"

template <class M> void d3_PawnGaugeValue(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t action = M::r32(p + 0x5EC);
    const float none = d3_rf<M>(0x001B3910);
    float r = none;
    if (action) {
        const float v = d3_rf<M>(p + 0x2AAC);
        if (v > d3_rf<M>(0x001B3914)) {
            const uint32_t kind = M::r32(action + 0x114);
            ctx->gpr[3] = kind;   // r3: the kind once it is read, else the pawn (as the original leaves it)
            const int32_t k = (int32_t)kind;
            if (!(k < 8 || k > 13)) r = v;
        }
    }
    ctx->fpr[1] = (double)r;
}
template void d3_PawnGaugeValue<MemDirect>(ppu_context*);
template void d3_PawnGaugeValue<MemOverlay>(ppu_context*);
