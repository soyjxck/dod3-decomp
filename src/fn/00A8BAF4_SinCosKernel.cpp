// D3FN 00A8BAF4 SinCosKernel ret=f1 depth=2 state=wip
// The C library's float sine/cosine (f1 = x, quarter turns to add: 0 sine, 1 cosine) (228 callers): x kept as a float
// in the caller's parameter area (entry + 0x30) and classed as 00A8B9D8 does (done in place); infinity: the domain
// error (00A8BA44 (0x20000000)) and the NaN at 019AC938; NaN: x; zero: x, or 1 for a cosine; else x outside the doubles
// at 01979128/30 reduced by 00A8B25C (x, 01979138), the quadrant q = x * 2/pi rounded (fctiwz of +-0.5), r = x less q
// times pi/2 in two parts, and below the threshold at 019AC948 r itself (or 1), else the cubic sine or cosine
// polynomial; negated for quadrants 2 and 3. Every step as the lifted code computes it.
// D3ALSO 00A8BA44 00A8B25C
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_SinCosKernel(ppu_context* ctx)
{
    using namespace ppud;
    const uint64_t entry = ctx->gpr[1];
    const uint32_t home = (uint32_t)entry + 0x30, q0 = (uint32_t)ctx->gpr[4];
    const auto c = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto d = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double v;
        memcpy(&v, &u, 8);
        return v;
    };
    d3_wf<M>(home, (float)ctx->fpr[1]);
    const uint32_t bits = M::r32(home), hi = bits >> 16, lo = bits & 0xFFFF;
    int cls;
    if ((hi & 0x7F80) == 0x7F80) cls = ((hi & 0x7F) || lo) ? 2 : 1;
    else cls = ((hi & 0x7FFF) || lo) ? -1 : 0;
    ctx->gpr[3] = (uint64_t)(int64_t)cls;
    if (cls == 1) {
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = 0x20000000;
        D3_CALL(M, ctx, 00A8BA44);
        ctx->gpr[1] = entry;
        ctx->fpr[1] = c(0x019AC938);
        return;
    }
    if (cls == 2 || (cls == 0 && !q0)) {
        ctx->fpr[1] = c(home);
        return;
    }
    if (cls == 0) {
        ctx->fpr[1] = c(0x01979120);
        return;
    }
    double x = c(home);
    if (x < d(0x01979128) || x > d(0x01979130)) {
        ctx->gpr[1] = entry - 0xA0;
        ctx->fpr[1] = x;
        ctx->fpr[2] = c(0x01979138);
        D3_CALL(M, ctx, 00A8B25C);
        ctx->gpr[1] = entry;
        x = ctx->fpr[1];
        d3_wf<M>(home, (float)x);
    }
    const double t = muls(x, c(0x0197913C));
    const int32_t q = t <= c(0x01979168) ? f2i32(subs(t, c(0x01979140))) : f2i32(adds(t, c(0x01979140)));
    const double qf = single((double)q);
    const double r = madds(qf, c(0x01979148), madds(qf, c(0x01979144), x));
    const uint32_t k = (uint32_t)(q & 3) + q0;
    const double thr = c(0x019AC948);
    double v;
    if (-thr >= r || r >= thr) {
        const double r2 = muls(r, r);
        if (k & 1) v = madds(r2, msubs(r2, madds(r2, c(0x01979150), c(0x01979154)), c(0x01979158)), c(0x01979120));
        else v = madds(muls(r, r2), msubs(r2, madds(r2, c(0x0197915C), c(0x01979160)), c(0x01979164)), r);
    } else v = (k & 1) ? c(0x01979120) : r;
    ctx->gpr[4] = k;
    ctx->fpr[1] = (k & 2) ? -v : v;
}
template void d3_SinCosKernel<MemDirect>(ppu_context*);
template void d3_SinCosKernel<MemOverlay>(ppu_context*);
