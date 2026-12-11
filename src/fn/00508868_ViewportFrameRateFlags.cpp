// D3FN 00508868 ViewportFrameRateFlags ret=r3,f1 depth=2
// UGameViewportClient slot 0x194 (client, f1 = time): with a game viewport (GEngine 01999164 -> 0x4B0): the frame time
// = the largest of three counters (01A12A74, 01A101A4, 01A12A80) times the double at 019AD610, at least f1 when f1 is
// above the double at 00508850; the rate = the constant at 00508858 when that is not below the time, else 0050885C over
// it. Then two bits of the object 005E54E8 (0199B880's word, 0) finds (0x330: 0x80000 and 0x40000) say whether the rate
// is below the viewport's 0x40 (and 0x40 less 00508864) clamped to [0050885C, 00508860], while 019BD670 and 019BD764
// are 0 and the first player's actor (0x4B4 -> [0] -> 0x40) lacks flag 0x4000 of 0x358. Steps as the lifted code.
// f1 is left as it came without a game viewport, else the second clamped limit (0x40 less 00508864).
// r3 is left with GEngine (the word at 01999164) without a game viewport, else the object 005E54E8 found.
#include "cpu/decomp.h"
#include "d3/world_info.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_ViewportFrameRateFlags(ppu_context* ctx)
{
    using namespace ppud;
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto d = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double x;
        memcpy(&x, &u, 8);
        return x;
    };
    const auto sel = [](double t, double a, double b) { return t >= 0.0 ? a : b; };
    const double in = ctx->fpr[1];
    uint32_t g = M::r32(0x01999164);
    ctx->gpr[3] = g;   // the original's r3 when it leaves here; set to 005E54E8's object below otherwise
    if (!M::r32(g + 0x4B0)) return;
    uint32_t x = M::r32(0x01A12A74);
    const uint32_t c = M::r32(0x01A12A80), b = M::r32(0x01A101A4);
    if (!(c < x)) x = c;
    const uint32_t big = x < b ? b : x;
    double t = single((double)(int64_t)big * d(0x019AD610));
    if (!(in < d(0x00508850) || in == d(0x00508850))) t = sel(subs(t, in), t, in);
    const double c8 = f(0x00508858), c12 = f(0x0050885C), c16 = f(0x00508860), c20 = f(0x00508864);
    const double rate = sel(c8 - t, c8, divs(c12, t));
    bool player_free = false;
    if ((int32_t)M::r32(g + 0x4B8) > 0) {
        const uint32_t p = M::r32(M::r32(g + 0x4B4));
        const uint32_t a = p ? M::r32(p + 0x40) : 0;
        if (a && !(M::r32(a + 0x358) >> 14 & 1)) player_free = true;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    ctx->gpr[3] = M::r32(0x0199B880);
    ctx->gpr[4] = 0;
    ctx->fpr[1] = c8;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    const uint32_t o = (uint32_t)ctx->gpr[3];
    const auto below = [&](double lim) {
        if (rate > lim || rate == lim) return 0u;
        return M::r32(0x019BD670) == 0 && M::r32(0x019BD764) == 0 && !player_free ? 1u : 0u;
    };
    g = M::r32(0x01999164);
    double v = f(M::r32(g + 0x4B0) + 0x40);
    double lim = sel(v - c12, sel(v - c16, c16, v), c12);
    uint32_t w = M::r32(o + 0x330);
    w = (w & ~0x80000u) | below(lim) << 19;
    M::w32(o + 0x330, w);
    g = M::r32(0x01999164);
    v = subs(f(M::r32(g + 0x4B0) + 0x40), c20);
    lim = sel(v - c12, sel(v - c16, c16, v), c12);
    w = (w & ~0x40000u) | below(lim) << 18;
    M::w32(o + 0x330, w);
    ctx->fpr[1] = lim;
}
template void d3_ViewportFrameRateFlags<MemDirect>(ppu_context*);
template void d3_ViewportFrameRateFlags<MemOverlay>(ppu_context*);
