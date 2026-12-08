// D3FN 0113F0F8 MatrixRemoveScaling ret=none state=wip
// FMatrix::RemoveScaling (matrix, f1 = tolerance) (5 callers): each of the three rows is divided by its length, unless
// its squared length is below the tolerance (then it is multiplied by the constant at 001D9DA8, 1). The inverse length
// is the original's: frsqrte, then three Newton steps y += (1 - s*y*y) * (0.5*y) with the constants at 001D9DA8 and
// 001D9DAC. Every step is done as the lifted code does it, in double on the registers' values: frsqrte is the exact
// 1/sqrt (not rounded), the single-precision steps round once, and NaNs follow the lifter's rules (ppu_fp_bin_nan,
// ppu_fmadd_nan).
#include "cpu/decomp.h"
#include <math.h>
#include <string.h>

namespace {
inline double quiet(double x)
{
    uint64_t u;
    memcpy(&u, &x, 8);
    u |= 0x0008000000000000ull;
    memcpy(&x, &u, 8);
    return x;
}
inline double default_nan()
{
    const uint64_t u = 0x7FF8000000000000ull;
    double x;
    memcpy(&x, &u, 8);
    return x;
}
inline double single(double r) { return (double)(float)r; }
inline double bin_nan(double a, double b) { return a != a ? quiet(a) : b != b ? quiet(b) : default_nan(); }
inline double muls(double a, double b)
{
    const double r = a * b;
    return single(r != r ? bin_nan(a, b) : r);
}
inline double subs(double a, double b)
{
    const double r = a - b;
    return single(r != r ? bin_nan(a, b) : r);
}
// fmadds / fnmsubs: (neg ? -1 : 1) * (a*c + (neg ? -b : b)), fused, rounded once.
inline double fused(double a, double c, double b, bool neg)
{
    const double r = fma(a, c, neg ? -b : b);
    if (r != r) return single(a != a ? quiet(a) : b != b ? quiet(b) : c != c ? quiet(c) : default_nan());
    return single(neg ? -r : r);
}
}  // namespace

template <class M> void d3_MatrixRemoveScaling(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3];
    const double tol = ctx->fpr[1];
    const double one = (double)d3_rf<M>(0x001D9DA8), half = (double)d3_rf<M>(0x001D9DAC);
    double e[3][3], scale[3];
    for (uint32_t r = 0; r < 3; r++)
        for (uint32_t c = 0; c < 3; c++) e[r][c] = (double)d3_rf<M>(m + r * 16 + c * 4);
    for (uint32_t r = 0; r < 3; r++) {
        double s = muls(e[r][1], e[r][1]);
        s = fused(e[r][0], e[r][0], s, false);
        s = fused(e[r][2], e[r][2], s, false);
        double y = 1.0 / sqrt(s);
        const double test = subs(s, tol);
        for (int k = 0; k < 3; k++) {
            const double sy = muls(s, y), hy = muls(half, y);
            y = fused(fused(sy, y, one, true), hy, y, false);
        }
        scale[r] = test >= 0.0 ? y : one;
    }
    for (uint32_t r = 0; r < 3; r++)
        for (uint32_t c = 0; c < 3; c++) d3_wf<M>(m + r * 16 + c * 4, (float)muls(e[r][c], scale[r]));
}
template void d3_MatrixRemoveScaling<MemDirect>(ppu_context*);
template void d3_MatrixRemoveScaling<MemOverlay>(ppu_context*);
