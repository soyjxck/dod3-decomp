// D3FN 0072DE50 ReadQualityLimits ret=none unused=f1,r3 depth=2
// (limits) (2 callers): from the settings object 005E54E8 finds (0199B880's word, 0): 4 = the top bit of its 0x5E8;
// 0xC = its 0x5EC held to [0, 20000]; 8 = 20000 when its 0x5F0 is above that, else the larger of it and 0xC; 0x10 =
// its 0x5FC held between the constants at 0072DE48 and 0072DE44 (fsel); 0x30 = 8, then (when found again) floor(pct *
// the constant at 0072DE4C * (8 - 0xC) + 0xC) with the percentage (0x5E4 -> 0x3C) held to [0, 100], by the inlined
// floorf; 0x34 = 1024 with 4 set, else its 0x5F4 held to [1, 900]. Steps as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/world_info.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_ReadQualityLimits(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto sel = [](double t, double a, double b) { return t >= 0.0 ? a : b; };
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto find = [&]() {
        ctx->gpr[3] = M::r32(0x0199B880);
        ctx->gpr[4] = 0;
        ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
        return (uint32_t)ctx->gpr[3];
    };
    const uint32_t o0 = find();
    M::w32(s + 4, M::r32(o0 + 0x5E8) >> 31);
    int32_t a = (int32_t)M::r32(o0 + 0x5EC);
    a = a > 20000 ? 20000 : a < 0 ? 0 : a;
    M::w32(s + 0xC, (uint32_t)a);
    const int32_t b = (int32_t)M::r32(o0 + 0x5F0);
    const int32_t hi = b > 20000 ? 20000 : (a > b ? a : b);
    M::w32(s + 8, (uint32_t)hi);
    const double v = f(o0 + 0x5FC), c2 = f(0x0072DE48), c1 = f(0x0072DE44);
    const double cl = sel(c1 - v, sel(v - c2, v, c2), c1);
    M::w32(s + 0x30, (uint32_t)hi);
    d3_wf<M>(s + 0x10, (float)cl);
    const uint32_t o = find();
    ctx->gpr[1] = sp;
    if (o) {
        int32_t p = (int32_t)M::r32(M::r32(o + 0x5E4) + 0x3C);
        p = p < 0 ? 0 : p >= 100 ? 100 : p;
        const int32_t lo = (int32_t)M::r32(s + 0xC), range = (int32_t)(M::r32(s + 8) - (uint32_t)lo);
        const double x = madds(muls(single((double)(int64_t)p), f(0x0072DE4C)), single((double)(int64_t)range),
                               single((double)(int64_t)lo));
        const int32_t ti = f2i32(x);
        const double tf = single((double)f2i64(x));
        const float df = (float)subs(tf, x), xf = (float)x;
        uint32_t db, xb;
        memcpy(&db, &df, 4);
        memcpy(&xb, &xf, 4);
        double r;
        if (!db || (int32_t)(xb & 0x7F800000u) >= 0x4B800000)
            r = x;
        else if (xb >> 31)
            r = single((double)(int64_t)(int32_t)((uint32_t)ti - 1));
        else
            r = tf;
        M::w32(s + 0x30, (uint32_t)f2i32(r));
    }
    uint32_t q = 1024;
    if (!M::r32(s + 4)) {
        const int32_t t = (int32_t)M::r32(o0 + 0x5F4);
        q = (uint32_t)(t > 900 ? 900 : t < 1 ? 1 : t);
    }
    M::w32(s + 0x34, q);
}
template void d3_ReadQualityLimits<MemDirect>(ppu_context*);
template void d3_ReadQualityLimits<MemOverlay>(ppu_context*);
