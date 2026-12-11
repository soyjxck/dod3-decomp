// D3FN 00960B18 PawnGuardApproach ret=none unused=f1,r3 depth=2
// (pawn, out) (1 caller): out's 0x94 takes the pawn's attack entry's (as 0095E080) 0x38; with flag 0x400000 of 0x844
// the pawn's slot 0xCA4 (pawn, -, entry, f1 = the entry's 0xC8) gives a rate, and 0x8A4 (and out's 0x94) move to 0x8A4
// + (out's 0x94 - 0x8A4) / rate. Steps as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnGuardApproach(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const auto entry = [&]() {
        const uint32_t c = M::r32(s + 0x460), b = M::r8(s + 0x842);
        const uint32_t i = b ? b : M::r32(M::r32(M::r32(c + 0x398) + 0xC8) + (uint32_t)M::r8(s + 0x455) * 196u + 0xA4);
        return M::r32(M::r32(c + 0x3E8) + 0x50) + i * 212u;
    };
    d3_wf<M>(o + 0x94, d3_rf<M>(entry() + 0x38));
    if (!(M::r32(s + 0x844) >> 22 & 1)) return;
    const uint32_t e = entry();
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0xCA4));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = s;
    ctx->gpr[4] = code;
    ctx->gpr[5] = e;
    ctx->fpr[1] = (double)d3_rf<M>(e + 0xC8);
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const double cur = (double)d3_rf<M>(s + 0x8A4);
    const double v = adds(cur, divs(subs((double)d3_rf<M>(o + 0x94), cur), ctx->fpr[1]));
    d3_wf<M>(s + 0x8A4, (float)v);
    d3_wf<M>(o + 0x94, (float)v);
}
template void d3_PawnGuardApproach<MemDirect>(ppu_context*);
template void d3_PawnGuardApproach<MemOverlay>(ppu_context*);
