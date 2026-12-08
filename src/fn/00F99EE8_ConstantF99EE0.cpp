// D3FN 00F99EE8 ConstantF99EE0 ret=f1 state=wip
// The float at 00F99EE0.
#include "cpu/decomp.h"

template <class M> void d3_ConstantF99EE0(ppu_context* ctx)
{
    ctx->fpr[1] = (double)d3_rf<M>(0x00F99EE0);
}
template void d3_ConstantF99EE0<MemDirect>(ppu_context*);
template void d3_ConstantF99EE0<MemOverlay>(ppu_context*);
