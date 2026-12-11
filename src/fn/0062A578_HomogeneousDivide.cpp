// D3FN 0062A578 HomogeneousDivide ret=none unused=f1 depth=2
// (out, ...) (11 callers): 00607548 fills a 4-float vector in the frame at 0x70 (the other arguments passed on); out =
// its x, y, z times 1/w (fdivs of the 1 at 0008C3F0, fmuls) and its w.
// D3ALSO 00607548
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_HomogeneousDivide(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t o = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t t = (uint32_t)(sp - 0x90) + 0x70;
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[3] = t;
    D3_CALL(M, ctx, 00607548);
    ctx->gpr[1] = sp;
    const double w = (double)d3_rf<M>(t + 0xC), inv = divs((double)d3_rf<M>(0x0008C3F0), w);
    const double x = (double)d3_rf<M>(t), y = (double)d3_rf<M>(t + 4), z = (double)d3_rf<M>(t + 8);
    d3_wf<M>(o + 0xC, (float)w);
    d3_wf<M>(o, (float)muls(inv, x));
    d3_wf<M>(o + 4, (float)muls(inv, y));
    d3_wf<M>(o + 8, (float)muls(inv, z));
}
template void d3_HomogeneousDivide<MemDirect>(ppu_context*);
template void d3_HomogeneousDivide<MemOverlay>(ppu_context*);
