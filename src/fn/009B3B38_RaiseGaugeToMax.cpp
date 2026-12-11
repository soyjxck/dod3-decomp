// D3FN 009B3B38 RaiseGaugeToMax ret=r3,f1 depth=2
// (pawn): while its gauge (0x5A4) is below its maximum (0x1228), adds what its slot 0x838 returns; the gauge is kept
// at most the maximum (fsel). Then 0x13B4 gets the constant at 0008C3F0 in states 7..9 with sub-state 2, else 0x474.
// Steps as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_RaiseGaugeToMax(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double mx = (double)d3_rf<M>(s + 0x1228);
    double g = (double)d3_rf<M>(s + 0x5A4);
    if (!(g > mx || g == mx)) {
        const uint32_t code = M::r32(M::r32(M::r32(s) + 0x838));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = s;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        g = adds((double)d3_rf<M>(s + 0x5A4), ctx->fpr[1]);
    }
    d3_wf<M>(s + 0x5A4, (float)(subs(mx, g) >= 0.0 ? g : mx));
    const uint32_t st = M::r8(s + 0x5E0);
    // r3 = the state when it is not 7..9, else the sub-state when it is not 2, else the constant's address; f1 = the
    // value copied (as the original leaves them)
    uint32_t r3 = st, at = s + 0x474;
    if (st == 7 || st == 8 || st == 9) {
        r3 = M::r8(s + 0x5E1);
        if (r3 == 2) r3 = at = 0x0008C3F0;
    }
    const double f1 = (double)d3_rf<M>(at);
    M::w32(s + 0x13B4, M::r32(at));
    ctx->gpr[3] = r3;
    ctx->fpr[1] = f1;
}
template void d3_RaiseGaugeToMax<MemDirect>(ppu_context*);
template void d3_RaiseGaugeToMax<MemOverlay>(ppu_context*);
