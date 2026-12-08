// D3FN 00A8BCCC SoundTan ret=f1 depth=2 state=wip
// The sound library's tangent (f1) (21 callers): outside the range the TOC's doubles at -0x7F08 / -0x7F00 give, the
// argument is first reduced by 00A8BE24 (f1, f2 = the TOC's float at -0x7EF8). Then n = x * (2/pi) rounded half away
// from zero (+-0.5 and fctiwz), r = x + n * c1 + n * c2 (fused), and: r itself (or -1/r for odd n) when |r| is below
// the threshold the TOC points at (-0x7EE4); otherwise a rational p(r) / q(r), or -q / p for odd n. Constants through
// the TOC (r2) as the original reads them; every step as the lifted code computes it (d3/ppu_double.h).
// D3ALSO 00A8BE24
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_SoundTan(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t toc = (uint32_t)ctx->gpr[2];
    const auto kf = [&](uint32_t off) { return (double)d3_rf<M>(toc - off); };
    const auto kd = [&](uint32_t off) {
        const uint64_t u = M::r64(toc - off);
        double d;
        memcpy(&d, &u, 8);
        return d;
    };
    double x = ctx->fpr[1];
    if (x < kd(0x7F08) || x > kd(0x7F00)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->fpr[2] = kf(0x7EF8);
        D3_CALL(M, ctx, 00A8BE24);
        ctx->gpr[1] = sp;
        x = ctx->fpr[1];
    }
    const double t = muls(x, kf(0x7EF4));
    const int32_t n = f2i32(t > kf(0x7ECC) ? adds(t, kf(0x7EF0)) : subs(t, kf(0x7EF0)));
    const double nf = single((double)(int64_t)n);
    const double r0 = madds(nf, kf(0x7EEC), x);
    const double thr = (double)d3_rf<M>(M::r32(toc - 0x7EE4));
    const double r = madds(nf, kf(0x7EE8), r0);
    if (!(-thr >= r) && r < thr) {
        ctx->fpr[1] = n & 1 ? divs(kf(0x7EE0), r) : r;
        return;
    }
    const double r2 = muls(r, r);
    double q = msubs(r2, kf(0x7EDC), kf(0x7ED8));
    const double r3 = muls(r, r2);
    q = madds(r2, q, kf(0x7ED4));
    const double p = madds(r3, kf(0x7ED0), r);
    ctx->fpr[1] = n & 1 ? divs(-q, p) : divs(p, q);
}
template void d3_SoundTan<MemDirect>(ppu_context*);
template void d3_SoundTan<MemOverlay>(ppu_context*);
