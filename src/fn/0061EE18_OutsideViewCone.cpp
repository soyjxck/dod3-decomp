// D3FN 0061EE18 OutsideViewCone ret=r3 depth=2 state=wip
// (view, axes, point, f1 = angle, f2 = radius) (1 caller): c = 00EDCDA8 (the angle times the doubles at 0061EE08 and
// 0061EE10, rounded to a float); 1 when c is above any of the view's three axis dots (its columns 0x60/0x70/0x80,
// 0x64/0x74/0x84, 0x68/0x78/0x88 against the axes' 0/0x10/0x20, 4/0x14/0x24, 8/0x18/0x28), or when the point is not
// within the radius of the view's origin (0x370); else 0. Every step as the lifted code computes it.
// D3ALSO 00EDCDA8
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_OutsideViewCone(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t v = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], p = (uint32_t)ctx->gpr[5];
    const double radius = ctx->fpr[2];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto d = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double x;
        memcpy(&x, &u, 8);
        return x;
    };
    const auto dmul = [](double x, double y) {
        const double r = x * y;
        return r != r ? bin_nan(x, y) : r;
    };
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->fpr[1] = single(dmul(dmul(ctx->fpr[1], d(0x0061EE08)), d(0x0061EE10)));
    D3_CALL(M, ctx, 00EDCDA8);
    ctx->gpr[1] = sp;
    const double c = ctx->fpr[1];
    const double d0 = madds(f(v + 0x80), f(a + 0x20), madds(f(v + 0x60), f(a), muls(f(v + 0x70), f(a + 0x10))));
    const double d1 = madds(f(v + 0x84), f(a + 0x24), madds(f(v + 0x64), f(a + 4), muls(f(v + 0x74), f(a + 0x14))));
    const double d2 = madds(f(v + 0x88), f(a + 0x28), madds(f(v + 0x68), f(a + 8), muls(f(v + 0x78), f(a + 0x18))));
    if (c > d0 || c > d1 || c > d2) {
        ctx->gpr[3] = 1;
        return;
    }
    const double dx = subs(f(v + 0x370), f(p)), dy = subs(f(v + 0x374), f(p + 4)), dz = subs(f(v + 0x378), f(p + 8));
    const double dist2 = madds(dz, dz, madds(dx, dx, muls(dy, dy))), r2 = muls(radius, radius);
    ctx->gpr[3] = dist2 < r2 || dist2 == r2 ? 0 : 1;
}
template void d3_OutsideViewCone<MemDirect>(ppu_context*);
template void d3_OutsideViewCone<MemOverlay>(ppu_context*);
