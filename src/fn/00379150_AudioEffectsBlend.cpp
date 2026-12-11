// D3FN 00379150 AudioEffectsBlend ret=none unused=f1,r3 depth=2
// (effects manager) (from UAudioDevice::Update): two settings blends by time. Reverb (60 bytes: a double time, then
// floats) at 0x50 from 0x10 to 0x90: alpha = (GCurrentTime (019BD690) - 0x10's time) / (0x90's time - 0x10's time) (in
// double, rounded to float; 1 when the span is not above the double at 00379148); at least 1 (the float at 00379140)
// takes the end, not above the float at 00379144 the start (as memcpy does), else 00379010 (current, start, start, end,
// f1 = alpha); then slot 2 (manager, current). EQ (36 bytes) at 0x100 from 0xD8 to 0x128 alike, its seven floats
// blended here (start * (1 - alpha) + end * alpha, fmuls/fmadds) with the time set to GCurrentTime; then slot 3.
// D3ALSO 00379010
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_AudioEffectsBlend(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const auto d = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double v;
        memcpy(&v, &u, 8);
        return v;
    };
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double one = f(0x00379140), lo = f(0x00379144), small = d(0x00379148);
    const auto alpha = [&](uint32_t a, uint32_t b) {
        const double span = d(b) - d(a);
        if (span < small || span == small) return one;
        return single((d(0x019BD690) - d(a)) / span);
    };
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto apply = [&](uint32_t slot, uint32_t cur) {
        const uint32_t code = M::r32(M::r32(M::r32(s) + slot));
        ctx->gpr[3] = s;
        ctx->gpr[4] = cur;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
    };
    double a = alpha(s + 0x10, s + 0x90);
    if (!(a < one)) M::move(s + 0x50, s + 0x90, 60);
    else if (!(a > lo)) M::move(s + 0x50, s + 0x10, 60);
    else {
        ctx->gpr[3] = s + 0x50;
        ctx->gpr[4] = s + 0x10;
        ctx->gpr[5] = s + 0x10;
        ctx->gpr[6] = s + 0x90;
        ctx->fpr[1] = a;
        D3_CALL(M, ctx, 00379010);
    }
    apply(0x8, s + 0x50);
    a = alpha(s + 0xD8, s + 0x128);
    if (!(a < one)) M::move(s + 0x100, s + 0x128, 36);
    else if (!(a > lo)) M::move(s + 0x100, s + 0xD8, 36);
    else {
        const double inv = subs(one, a);
        double v[7];
        for (uint32_t k = 0; k < 7; k++) v[k] = madds(f(s + 0xE0 + 4 * k), inv, muls(f(s + 0x130 + 4 * k), a));
        M::w64(s + 0x100, M::r64(0x019BD690));
        for (uint32_t k = 0; k < 7; k++) d3_wf<M>(s + 0x108 + 4 * k, (float)v[k]);
    }
    apply(0xC, s + 0x100);
    ctx->gpr[1] = sp;
}
template void d3_AudioEffectsBlend<MemDirect>(ppu_context*);
template void d3_AudioEffectsBlend<MemOverlay>(ppu_context*);
