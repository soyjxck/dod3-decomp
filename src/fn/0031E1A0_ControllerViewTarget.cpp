// D3FN 0031E1A0 ControllerViewTarget ret=none state=wip
// AController slot 0x410 (out, controller): out = the three floats at the controller's 0x1CC -> 0x134.
#include "cpu/decomp.h"

template <class M> void d3_ControllerViewTarget(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[4] + 0x1CC), o = (uint32_t)ctx->gpr[3];
    for (uint32_t k = 0; k < 12; k += 4) d3_wf<M>(o + k, d3_rf<M>(p + 0x134 + k));
}
template void d3_ControllerViewTarget<MemDirect>(ppu_context*);
template void d3_ControllerViewTarget<MemOverlay>(ppu_context*);
