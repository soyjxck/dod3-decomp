// D3FN 00E24420 StartBlendTo ret=none unused=f1
// (blend, f1 = target) (2 callers): the target clamped to [0, the TOC's float at -0x1F80]; unless it equals the
// current value (0xD8): from 0xAE0 the target, the start time (the current time 0xABC), the start value, and the end
// time = start + |target - current| * (length - p) + p, p = the length (0) times the TOC's float at -0x1F7C. Steps as the
// lifted code computes them (d3/ppu_double.h).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_StartBlendTo(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], toc = (uint32_t)ctx->gpr[2];
    const double k = (double)d3_rf<M>(toc - 0x1F80);
    double t = ctx->fpr[1];
    if (t < k) {
        if (t <= 0.0) t = 0.0;
    } else t = k;
    const double cur = (double)d3_rf<M>(s + 0xD8);
    if (cur == t) {
        ctx->fpr[1] = t;
        return;
    }
    const double d = subs(t, cur), len = (double)d3_rf<M>(s);
    const double part = muls(len, (double)d3_rf<M>(toc - 0x1F7C));
    const uint32_t now = M::r32(s + 0xABC);
    M::w32(s + 0xAE4, now);
    d3_wf<M>(s + 0xAE0, (float)t);
    d3_wf<M>(s + 0xAEC, (float)cur);
    const double span = madds(fabs(d), subs(len, part), part);
    float nowf;
    memcpy(&nowf, &now, 4);
    d3_wf<M>(s + 0xAE8, (float)adds((double)nowf, span));
    ctx->fpr[1] = t;
}
template void d3_StartBlendTo<MemDirect>(ppu_context*);
template void d3_StartBlendTo<MemOverlay>(ppu_context*);
