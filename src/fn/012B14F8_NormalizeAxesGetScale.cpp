// D3FN 012B14F8 NormalizeAxesGetScale ret=none state=wip
// (out scale, matrix, f1 = tolerance) (1 caller): each of the matrix's three axis rows (0, 0x10, 0x20) whose squared
// length exceeds the tolerance is scaled to unit length by frsqrte and three Newton steps (constants at 011896EC /
// 011896F0) and its length (fsqrts) written to out; other axes write the constant at 011896E8. The first row's test is
// "not at most" (a NaN length normalises), the others' "above". Every step as the lifted code computes it.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>

namespace {
// Returns 1/|row| as the original refines it.
inline double refine(double len2, double h, double one)
{
    using namespace ppud;
    double y = 1.0 / sqrt(len2);
    for (int k = 0; k < 3; k++) {
        const double t = fused(muls(len2, y), y, one, true, true);
        y = madds(t, muls(h, y), y);
    }
    return y;
}
}  // namespace

template <class M> void d3_NormalizeAxesGetScale(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t out = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4];
    const double tol = ctx->fpr[1];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double c0 = f(0x011896E8), h = f(0x011896EC), one = f(0x011896F0);
    double scale[3] = { c0, c0, c0 };
    for (uint32_t r = 0; r < 3; r++) {
        const uint32_t row = m + r * 16;
        const double x = f(row), y = f(row + 4), z = f(row + 8);
        const double len2 = madds(z, z, madds(x, x, muls(y, y)));
        if (r == 0 ? (len2 < tol || len2 == tol) : !(len2 > tol)) continue;
        const double inv = refine(len2, h, one);
        scale[r] = single(sqrt(len2));
        d3_wf<M>(row, (float)muls(x, inv));
        d3_wf<M>(row + 4, (float)muls(y, inv));
        d3_wf<M>(row + 8, (float)muls(z, inv));
    }
    for (uint32_t i = 0; i < 3; i++) d3_wf<M>(out + i * 4, (float)scale[i]);
}
template void d3_NormalizeAxesGetScale<MemDirect>(ppu_context*);
template void d3_NormalizeAxesGetScale<MemOverlay>(ppu_context*);
