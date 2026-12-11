// D3FN 00A657D8 WithinReach ret=r3,f1
// vt_017628C8 slot 0xE10 (self, &other): 1 when the squared distance from the other's location (0x54) raised by its
// 0x388 -> 0x1D8 in z to the own location is below the constant at 00A657D4 (or not a number), else 0. The steps
// (fmuls, then two fmadds) as the lifted code computes them. f1 is left with the squared distance, as the original
// leaves it (a virtual slot: its callers are not all known).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_WithinReach(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], o = M::r32((uint32_t)ctx->gpr[4]);
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double dy = subs(f(s + 0x58), f(o + 0x58)), dx = subs(f(s + 0x54), f(o + 0x54));
    const double dz = subs(f(s + 0x5C), adds(f(o + 0x5C), f(M::r32(o + 0x388) + 0x1D8)));
    const double d = madds(dz, dz, madds(dx, dx, muls(dy, dy)));
    const double lim = f(0x00A657D4);
    ctx->gpr[3] = (d > lim || d == lim) ? 0 : 1;
    ctx->fpr[1] = d;
}
template void d3_WithinReach<MemDirect>(ppu_context*);
template void d3_WithinReach<MemOverlay>(ppu_context*);
