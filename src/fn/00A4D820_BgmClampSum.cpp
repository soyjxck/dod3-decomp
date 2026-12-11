// D3FN 00A4D820 BgmClampSum ret=r3,f1
// USqex03GameBGMManager slot 0x134 (f1, f2): v = f2 + f1 (single); with k0, k1 the constants at 00089B90 and
// 00089B94: when f2 is at most k0, v but at least k0, else v but at most k1 (fsel in double, as the lifted code).
// r3 is left at 00089B90 (the constants' address), as the original leaves it (a virtual slot).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_BgmClampSum(ppu_context* ctx)
{
    using namespace ppud;
    const double a = ctx->fpr[1], b = ctx->fpr[2];
    const double k0 = (double)d3_rf<M>(0x00089B90), k1 = (double)d3_rf<M>(0x00089B94);
    const double v = adds(b, a);
    const double lo = k0 - v >= 0.0 ? k0 : v, hi = v - k1 >= 0.0 ? k1 : v;
    ctx->fpr[1] = k0 - b >= 0.0 ? lo : hi;
    ctx->gpr[3] = 0x00089B90u;
}
template void d3_BgmClampSum<MemDirect>(ppu_context*);
template void d3_BgmClampSum<MemOverlay>(ppu_context*);
