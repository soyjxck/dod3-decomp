// D3FN 00E6E21C NodeScaleFactor ret=f1 depth=2 state=wip
// (node) (13 callers): the two scales of 00E6265C (node + 0x74, node + 0x104) times 0x204, through 00E95238 (00E6F16C
// (node) twice as r3/r4, 0), times 0x1F0 (fmuls, in the original's order).
// D3ALSO 00E6265C 00E6F16C 00E95238
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_NodeScaleFactor(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = s + 0x74;
    D3_CALL(M, ctx, 00E6265C);
    const double a = ctx->fpr[1];
    ctx->gpr[3] = s + 0x104;
    D3_CALL(M, ctx, 00E6265C);
    const double v = muls(muls(a, ctx->fpr[1]), (double)d3_rf<M>(s + 0x204));
    ctx->gpr[3] = s;
    D3_CALL(M, ctx, 00E6F16C);
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[5] = 0;
    ctx->fpr[1] = v;
    D3_CALL(M, ctx, 00E95238);
    ctx->gpr[1] = sp;
    ctx->fpr[1] = muls(ctx->fpr[1], (double)d3_rf<M>(s + 0x1F0));
}
template void d3_NodeScaleFactor<MemDirect>(ppu_context*);
template void d3_NodeScaleFactor<MemOverlay>(ppu_context*);
