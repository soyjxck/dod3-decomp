// D3FN 002CD308 ScaleViewport ret=none unused=f1,r3
// (object, &x, &y, &width, &height) (1 caller): unless the screen scale at 01A130E0 equals the constant at 002CD2F4 or
// the object's 0x420 is set: with s = that scale * the constant at 002CD2F8 clamped to [002CD2FC, 002CD300] (fsel in
// double), width and height become (int)(s * them) (fctiwz, saturating as the lifter does), at least 1, and x and y
// move by half of what was taken off (unsigned).
#include "cpu/decomp.h"
#include <math.h>
#include <stdint.h>

template <class M> void d3_ScaleViewport(ppu_context* ctx)
{
    const uint32_t k = 0x002CD2F4;
    const float scale = d3_rf<M>(0x01A130E0);
    if (scale == d3_rf<M>(k) || M::r32((uint32_t)ctx->gpr[3] + 0x420)) return;
    const uint32_t px = (uint32_t)ctx->gpr[4], py = (uint32_t)ctx->gpr[5], pw = (uint32_t)ctx->gpr[6], ph = (uint32_t)ctx->gpr[7];
    const float k1 = d3_rf<M>(k + 4), k2 = d3_rf<M>(k + 8), k3 = d3_rf<M>(k + 0xC);
    const float s1 = scale * k1;
    const float lo = (double)s1 - (double)k3 >= 0.0 ? k3 : s1;
    const float c = (double)s1 - (double)k2 >= 0.0 ? lo : k2;
    const uint32_t w = M::r32(pw), x = M::r32(px), y = M::r32(py), h = M::r32(ph);
    const auto f2i = [](double v) -> int32_t {
        if (v != v) return INT32_MIN;
        const double t = trunc(v);
        return t >= 2147483647.0 ? INT32_MAX : t <= -2147483648.0 ? INT32_MIN : (int32_t)t;
    };
    int32_t nw = f2i((double)(c * (float)(double)w));
    if (nw <= 1) nw = 1;
    M::w32(pw, (uint32_t)nw);
    int32_t nh = f2i((double)(c * (float)(double)h));
    if (nh <= 1) nh = 1;
    M::w32(ph, (uint32_t)nh);
    M::w32(px, x + ((w - M::r32(pw)) >> 1));
    M::w32(py, y + ((h - M::r32(ph)) >> 1));
}
template void d3_ScaleViewport<MemDirect>(ppu_context*);
template void d3_ScaleViewport<MemOverlay>(ppu_context*);
