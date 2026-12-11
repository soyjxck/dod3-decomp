// D3FN 0096B790 PawnStepPosition ret=f1
// ASqex03GamePawn slot 0x9AC: the point at 0x8F0 becomes the last one (0x858) and the step from the old last one to
// it goes to 0x84C (PPC NaN steps).
#include "d3/ppc_fp.h"

template <class M> void d3_PawnStepPosition(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    float d[3];
    for (uint32_t k = 0; k < 3; k++) d[k] = fp::Ppc::sub(d3_rf<M>(p + 0x8F0 + 4 * k), d3_rf<M>(p + 0x858 + 4 * k));
    M::move(p + 0x858, p + 0x8F0, 12);   // a raw copy: no swaps
    for (uint32_t k = 0; k < 3; k++) d3_wf<M>(p + 0x84C + 4 * k, d[k]);
    ctx->fpr[1] = (double)d3_rf<M>(p + 0x8F0);   // f1 = the new point's x, as the original leaves it
}
template void d3_PawnStepPosition<MemDirect>(ppu_context*);
template void d3_PawnStepPosition<MemOverlay>(ppu_context*);
