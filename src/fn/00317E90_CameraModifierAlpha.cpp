// D3FN 00317E90 CameraModifierAlpha ret=f1 state=wip
// UCameraModifier slot 0x130: the constant at 00089B90 when bit 30 of 0x3C is set, else the one at 00089B94.
#include "cpu/decomp.h"

template <class M> void d3_CameraModifierAlpha(ppu_context* ctx)
{
    ctx->fpr[1] = (double)d3_rf<M>(M::r32((uint32_t)ctx->gpr[3] + 0x3C) >> 30 & 1 ? 0x00089B90 : 0x00089B94);
}
template void d3_CameraModifierAlpha<MemDirect>(ppu_context*);
template void d3_CameraModifierAlpha<MemOverlay>(ppu_context*);
