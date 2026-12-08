// D3FN 005B4F70 SkelControlStrength ret=f1 state=wip
// USkelControlBase slot 0x160 (17 classes): the strength at 0x48, times the blend at 0x7C (or the constant at
// 0008C3F0, 1, minus it when bit 27 of the flags at 0x58 is set) when bit 28 is set. NaNs as the PPC makes them.
#include "d3/ppc_fp.h"

template <class M> void d3_SkelControlStrength(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(s + 0x58);
    const float k = d3_rf<M>(s + 0x48);
    if (!(w >> 28 & 1)) {
        ctx->fpr[1] = (double)k;
        return;
    }
    float b = d3_rf<M>(s + 0x7C);
    if (w >> 27 & 1) b = fp::Ppc::sub(d3_rf<M>(0x0008C3F0), b);
    ctx->fpr[1] = (double)fp::Ppc::mul(k, b);
}
template void d3_SkelControlStrength<MemDirect>(ppu_context*);
template void d3_SkelControlStrength<MemOverlay>(ppu_context*);
