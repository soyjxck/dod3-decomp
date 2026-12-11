// D3FN 002CD460 ScaleViewportRect ret=none unused=f1,r3
// (object, &x, &y, &width, &height, f1 = x, f2 = y, f3 = width, f4 = height) (2 callers, UGameViewportClient slot 0x16C
// among them): the rectangle stored as ints (fctiwz). When 0x35C is set, the object's scale (0x358) is below the
// constant at 002CD44C and 0x420 is 0: the screen scale (01A130E0) times the constant at 002CD450, clamped to
// [002CD454, 002CD458] (fsel in double), divides width and height, and x and y move by (the new size - the old) times
// the constant at 002CD45C (fnmsubs). Every step as the lifted code computes it (d3/ppu_double.h).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_ScaleViewportRect(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], px = (uint32_t)ctx->gpr[4], py = (uint32_t)ctx->gpr[5];
    const uint32_t pw = (uint32_t)ctx->gpr[6], ph = (uint32_t)ctx->gpr[7];
    const double x = ctx->fpr[1], y = ctx->fpr[2], w = ctx->fpr[3], h = ctx->fpr[4];
    const uint32_t k = 0x002CD44C;
    const auto kf = [&](uint32_t off) { return (double)d3_rf<M>(k + off); };
    bool scale = M::r32(s + 0x35C) != 0;
    if (scale) {
        const double f = (double)d3_rf<M>(s + 0x358);
        scale = !(f > kf(0) || f == kf(0)) && !M::r32(s + 0x420);
    }
    if (!scale) {
        M::w32(pw, (uint32_t)f2i32(w));
        M::w32(ph, (uint32_t)f2i32(h));
        M::w32(px, (uint32_t)f2i32(x));
        M::w32(py, (uint32_t)f2i32(y));
        return;
    }
    const double s1 = muls((double)d3_rf<M>(0x01A130E0), kf(4));
    const double hi = kf(0xC), lo = kf(8);
    const double c = s1 - lo >= 0.0 ? (s1 - hi >= 0.0 ? hi : s1) : lo;
    const double nw = divs(w, c), nh = divs(h, c);
    M::w32(pw, (uint32_t)f2i32(nw));
    M::w32(ph, (uint32_t)f2i32(nh));
    const double k4 = kf(0x10);
    const double dw = subs(single((double)M::r32(pw)), w);
    M::w32(px, (uint32_t)f2i32(fused(dw, k4, x, true, true)));
    const double dh = subs(single((double)M::r32(ph)), h);
    M::w32(py, (uint32_t)f2i32(fused(dh, k4, y, true, true)));
}
template void d3_ScaleViewportRect<MemDirect>(ppu_context*);
template void d3_ScaleViewportRect<MemOverlay>(ppu_context*);
