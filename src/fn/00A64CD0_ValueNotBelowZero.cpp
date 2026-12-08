// D3FN 00A64CD0 ValueNotBelowZero ret=r3 state=wip
// (slot 0x14C of vtable 0175CEC8): 1 when its float at 0x78 is not below the constant at 000F8700, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ValueNotBelowZero(ppu_context* ctx)
{
    const double v = (double)d3_rf<M>((uint32_t)ctx->gpr[3] + 0x78);
    ctx->gpr[3] = v < (double)d3_rf<M>(0x000F8700) ? 0 : 1;
}
template void d3_ValueNotBelowZero<MemDirect>(ppu_context*);
template void d3_ValueNotBelowZero<MemOverlay>(ppu_context*);
