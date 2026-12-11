// D3FN 0031E1A0 ControllerViewTarget ret=f1
// AController slot 0x410 (out, controller): out = the three floats at the controller's 0x1CC -> 0x134.
// f1 is left with the third float (0x13C), as the original leaves it.
#include "cpu/decomp.h"

template <class M> void d3_ControllerViewTarget(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[4] + 0x1CC), o = (uint32_t)ctx->gpr[3];
    float v = 0;
    for (uint32_t k = 0; k < 12; k += 4) {
        v = d3_rf<M>(p + 0x134 + k);
        d3_wf<M>(o + k, v);
    }
    ctx->fpr[1] = (double)v;
}
template void d3_ControllerViewTarget<MemDirect>(ppu_context*);
template void d3_ControllerViewTarget<MemOverlay>(ppu_context*);
