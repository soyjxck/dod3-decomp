// D3FN 00A8B824 AtanApprox ret=f1 state=wip
// (x, octant flags): the arctangent kernel of the sound library: above tan 15 degrees x becomes (x*sqrt3 - 1) /
// (x + sqrt3) (and flag 1 is set); outside +-the small threshold (the word the TOC points at -0x7F70) the rational
// (x + x^3*a) / (x^2*(x^2*b + c) + 1); then flag 2 negates, the table at the TOC's -0x7F60 adds the octant's angle
// (flags & 7), and flag 8 negates the result. All constants are read through the TOC (r2) as the original does, and
// each single-precision step is done as the lifted code does it: in double on the registers' values, then rounded.
#include "cpu/decomp.h"
#include <math.h>

namespace {
inline double s(double v) { return (double)(float)v; }                    // frsp
inline double muls(double a, double b) { return s(a * b); }
inline double adds(double a, double b) { return s(a + b); }
inline double divs(double a, double b) { return s(a / b); }
inline double madds(double a, double c, double b) { return s(fma(a, c, b)); }
}  // namespace

template <class M> void d3_AtanApprox(ppu_context* ctx)
{
    const uint32_t toc = (uint32_t)ctx->gpr[2];
    const auto k = [&](uint32_t off) { return (double)d3_rf<M>(toc - off); };
    double x = ctx->fpr[1];
    uint32_t flags = (uint32_t)ctx->gpr[4];
    if (x > k(0x7F7C)) {
        const double s3 = k(0x7F78), one = k(0x7F74);
        x = divs(madds(x, s3, -one), adds(x, s3));
        flags |= 1;
    }
    const double small = (double)d3_rf<M>(M::r32(toc - 0x7F70));
    if (-small > x || x > small) {
        const double x2 = muls(x, x);
        const double x3 = muls(x, x2);
        const double c = madds(x2, k(0x7F68), k(0x7F64));
        x = divs(madds(x3, k(0x7F6C), x), madds(x2, c, k(0x7F74)));
    }
    if (flags & 2) x = -x;
    x = adds(x, (double)d3_rf<M>(M::r32(toc - 0x7F60) + ((flags & 7) << 2)));
    if (flags & 8) x = -x;
    ctx->fpr[1] = x;
}
template void d3_AtanApprox<MemDirect>(ppu_context*);
template void d3_AtanApprox<MemOverlay>(ppu_context*);
