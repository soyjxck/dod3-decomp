// D3FN 00F3E200 InterpCurveFloatEval ret=f1 unused=r3
// FInterpCurveFloat::Eval (curve, -, &default, &point index or 0, f1 = in) (29 callers): curve { points 0 (20 bytes:
// in 0, out 4, arrive tangent 8, leave tangent 0xC, mode byte 0x10), count 4, method byte 0xC }. No points: *default
// (index -1). Before the first point or after the last: that point's out. Otherwise the segment whose end is the first
// point above `in`: its start's out when the gap is at most the constant at 00F3E1E8 or the start's mode is constant
// (2); a lerp for mode 0; else the Hermite curve, with the tangents as stored when the method byte is 2, else scaled by
// the gap (constants at 00F3E1EC..00F3E1F8). The index written is the segment's start. Every step as the lifted code
// computes it (d3/ppu_double.h).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_InterpCurveFloatEval(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t c = (uint32_t)ctx->gpr[3], dflt = (uint32_t)ctx->gpr[5], pidx = (uint32_t)ctx->gpr[6];
    const double in = ctx->fpr[1];
    const int32_t n = (int32_t)M::r32(c + 4);
    const auto set_index = [&](int32_t i) {
        if (pidx) M::w32(pidx, (uint32_t)i);
    };
    const auto f = [&](uint32_t at) { return (double)d3_rf<M>(at); };
    if (n == 0) {
        set_index(-1);
        ctx->fpr[1] = f(dflt);
        return;
    }
    if (n < 2 || !(in > f(M::r32(c)))) {
        set_index(0);
        ctx->fpr[1] = f(M::r32(c) + 4);
        return;
    }
    const uint32_t last = (uint32_t)(n - 1) * 20u;
    if (!(in < f(M::r32(c) + last))) {
        set_index(n - 1);
        ctx->fpr[1] = f(M::r32(c) + last + 4);
        return;
    }
    const uint32_t pts = M::r32(c);
    int32_t i = 1;
    while (i < n && (in > f(pts + (uint32_t)i * 20u) || in == f(pts + (uint32_t)i * 20u))) i++;
    if (!(i < n)) {
        set_index(n - 1);
        ctx->fpr[1] = f(M::r32(c) + last + 4);
        return;
    }
    const uint32_t o0 = (uint32_t)(i - 1) * 20u, o1 = (uint32_t)i * 20u;
    const double gap = subs(f(pts + o1), f(pts + o0));
    const uint32_t k = 0x00F3E1E8;
    if (gap < f(k) || gap == f(k) || M::r8(pts + o0 + 0x10) == 2) {
        set_index(i - 1);
        ctx->fpr[1] = f(M::r32(c) + o0 + 4);
        return;
    }
    const double a = divs(subs(in, f(pts + o0)), gap);
    set_index(i - 1);
    const uint32_t p = pidx ? M::r32(c) : pts;
    const uint32_t p0 = p + o0, p1 = p + o1;
    if (M::r8(p0 + 0x10) == 0) {
        const double v0 = f(p0 + 4);
        ctx->fpr[1] = madds(a, subs(f(p1 + 4), v0), v0);
        return;
    }
    const double c16 = f(k + 0x10), c12 = f(k + 0xC), c4 = f(k + 4), c8 = f(k + 8);
    const double a2 = muls(a, a), a2c = muls(a2, c16), a3 = muls(a2, a);
    const double h10 = adds(fused(a2, c12, a3, true, true), a);       // fnmsubs: a3 - a2*c12, then + a
    const double h00 = adds(msubs(a3, c12, a2c), c8);                  // a3*c12 - a2*c16 + c8
    const double h01 = madds(a3, c4, a2c);                             // a3*c4 + a2*c16
    const double h11 = subs(a3, a2);
    if (M::r8(c + 0xC) == 2) {
        const double t = muls(h10, f(p0 + 0xC));
        ctx->fpr[1] = madds(h01, f(p1 + 4), madds(h11, f(p1 + 8), madds(h00, f(p0 + 4), t)));
        return;
    }
    const double leave = muls(f(p0 + 0xC), gap), arrive = muls(f(p1 + 8), gap);
    const double t = muls(h10, leave);
    ctx->fpr[1] = madds(h01, f(p1 + 4), madds(h11, arrive, madds(h00, f(p0 + 4), t)));
}
template void d3_InterpCurveFloatEval<MemDirect>(ppu_context*);
template void d3_InterpCurveFloatEval<MemOverlay>(ppu_context*);
