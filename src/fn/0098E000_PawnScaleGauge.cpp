// D3FN 0098E000 PawnScaleGauge ret=r3,f1
// ASqex03GamePawn slot 0xC54: with a gauge object (0x23E0): flag 0x10000000 of its 0x50 set and its 0x1B8 = the
// pawn's 0x2CC0 -> 0x1C0 times (c - 0x14D4 * c) for c the constant at 00450C60 (fnmsubs). Steps as the lifted code.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnScaleGauge(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t o = M::r32(p + 0x23E0);
    if (!o) return;
    const double c = (double)d3_rf<M>(0x00450C60);
    const double v = fused((double)d3_rf<M>(p + 0x14D4), c, c, true, true);
    M::w32(o + 0x50, M::r32(o + 0x50) | 0x10000000u);
    const double r = muls((double)d3_rf<M>(M::r32(p + 0x2CC0) + 0x1C0), v);
    const uint32_t g = M::r32(p + 0x23E0);
    d3_wf<M>(g + 0x1B8, (float)r);
    // r3 = the gauge object and f1 = the value stored (with none, the pawn and f1 as they came in)
    ctx->gpr[3] = g;
    ctx->fpr[1] = r;
}
template void d3_PawnScaleGauge<MemDirect>(ppu_context*);
template void d3_PawnScaleGauge<MemOverlay>(ppu_context*);
