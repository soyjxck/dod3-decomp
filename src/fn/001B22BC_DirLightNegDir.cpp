// D3FN 001B22BC DirLightNegDir ret=none state=wip
// UDirectionalLightComponent slot 0x168 (out, light): out = -(direction (0x68, 0x78, 0x88) * 0x168), w 0 (fmuls,
// fneg).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_DirLightNegDir(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], l = (uint32_t)ctx->gpr[4];
    const double s = (double)d3_rf<M>(l + 0x168);
    const double x = ppud::muls((double)d3_rf<M>(l + 0x68), s), y = ppud::muls((double)d3_rf<M>(l + 0x78), s);
    const double z = ppud::muls((double)d3_rf<M>(l + 0x88), s);
    M::w32(o + 0xC, 0);
    d3_wf<M>(o, (float)-x);
    d3_wf<M>(o + 4, (float)-y);
    d3_wf<M>(o + 8, (float)-z);
}
template void d3_DirLightNegDir<MemDirect>(ppu_context*);
template void d3_DirLightNegDir<MemOverlay>(ppu_context*);
