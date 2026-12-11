// D3FN 00F99EE8 ConstantF99EE0 ret=r3,f1
// The float at 00F99EE0.
#include "cpu/decomp.h"

template <class M> void d3_ConstantF99EE0(ppu_context* ctx)
{
    // A pointer target, so hand back what the original leaves in r3 too: the address it loaded the float from.
    ctx->gpr[3] = 0x00F99EE0;
    ctx->fpr[1] = (double)d3_rf<M>(0x00F99EE0);
}
template void d3_ConstantF99EE0<MemDirect>(ppu_context*);
template void d3_ConstantF99EE0<MemOverlay>(ppu_context*);
