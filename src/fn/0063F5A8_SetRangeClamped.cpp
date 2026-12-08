// D3FN 0063F5A8 SetRangeClamped ret=none state=wip
// (out, f1, f2, f3) (3 callers): f1 and f2 to 0x50 and 0x54; to 0x58 the constant at 0041EE64 when the one at 0041EE60
// minus f3 is not below 0 (in double, fsub; fsel), else f3.
#include "cpu/decomp.h"

template <class M> void d3_SetRangeClamped(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    const double k0 = (double)d3_rf<M>(0x0041EE60), k1 = (double)d3_rf<M>(0x0041EE64), c = ctx->fpr[3];
    d3_wf<M>(o + 0x50, (float)ctx->fpr[1]);
    d3_wf<M>(o + 0x54, (float)ctx->fpr[2]);
    const double sel = k0 - c >= 0.0 ? k1 : c;
    ctx->fpr[1] = sel;
    d3_wf<M>(o + 0x58, (float)sel);
}
template void d3_SetRangeClamped<MemDirect>(ppu_context*);
template void d3_SetRangeClamped<MemOverlay>(ppu_context*);
