// D3FN 00989E78 WrapAngle ret=r3,f1
// ASqex03GamePawn slot 0xBCC (angle): brought into [-pi, pi] by steps of 2 pi (the doubles at 00989E60), each step
// done in double and rounded to float, in the original's loop of two steps per test (which a NaN leaves after two).
// An angle already in range comes back as it came.
#include "cpu/decomp.h"
#include <string.h>

namespace {
template <class M> inline double dbl(uint32_t ea)
{
    const uint64_t b = M::r64(ea);
    double d;
    memcpy(&d, &b, 8);
    return d;
}
}  // namespace

template <class M> void d3_WrapAngle(ppu_context* ctx)
{
    double x = ctx->fpr[1];
    const double hi = dbl<M>(0x00989E60), turn = dbl<M>(0x00989E68), lo = dbl<M>(0x00989E70);
    if (!(x <= hi))
        for (;;) {
            x = (double)(float)(x - turn);
            if (x <= hi) break;
            x = (double)(float)(x - turn);
            if (!(x > hi)) break;
        }
    if (!(x > lo))
        for (;;) {
            x = (double)(float)(x + turn);
            if (x > lo) break;
            x = (double)(float)(x + turn);
            if (!(x <= lo)) break;
        }
    ctx->fpr[1] = x;
    ctx->gpr[3] = 0x00989E60;   // r3 = the constants' address, as the original leaves it
}
template void d3_WrapAngle<MemDirect>(ppu_context*);
template void d3_WrapAngle<MemOverlay>(ppu_context*);
