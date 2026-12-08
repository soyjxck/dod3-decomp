// D3FN 00FDB1F8 SphereReach ret=r3 state=wip
// A virtual slot (self, &sphere) : 1 when the sphere's centre (0) is within the own radius (0x2C4) plus the sphere's
// (0x18) of the own location (0xA0), else 0. The steps (fmuls, two fmadds) as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_SphereReach(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double dy = subs(f(o + 4), f(s + 0xA4)), dx = subs(f(o), f(s + 0xA0)), dz = subs(f(o + 8), f(s + 0xA8));
    const double r = adds(f(s + 0x2C4), f(o + 0x18));
    const double d = madds(dz, dz, madds(dx, dx, muls(dy, dy))), rr = muls(r, r);
    ctx->gpr[3] = (d < rr || d == rr) ? 1 : 0;
}
template void d3_SphereReach<MemDirect>(ppu_context*);
template void d3_SphereReach<MemOverlay>(ppu_context*);
