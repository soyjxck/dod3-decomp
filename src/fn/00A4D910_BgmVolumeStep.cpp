// D3FN 00A4D910 BgmVolumeStep ret=none state=wip
// USqex03GameBGMManager slot 0x13C (manager, f1 = time): the volume at 0x94 moves by rate (0x9C) * time (fused) and
// stops at the target (0x98): from above when the rate is not above the constant at 0008B6F0 (0), else from below.
#include "d3/ppc_fp.h"

template <class M> void d3_BgmVolumeStep(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const float rate = d3_rf<M>(s + 0x9C), target = d3_rf<M>(s + 0x98);
    const float v = fp::Ppc::madd(rate, (float)ctx->fpr[1], d3_rf<M>(s + 0x94));
    const float r = rate <= d3_rf<M>(0x0008B6F0) ? ((double)target - (double)v >= 0.0 ? target : v)
                                                 : ((double)v - (double)target >= 0.0 ? target : v);
    ctx->fpr[1] = (double)r;
    d3_wf<M>(s + 0x94, r);
}
template void d3_BgmVolumeStep<MemDirect>(ppu_context*);
template void d3_BgmVolumeStep<MemOverlay>(ppu_context*);
