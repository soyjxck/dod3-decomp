// D3FN 011404B0 VectorDivide ret=f1
// (out, vector, f1) (5 callers): out = vector * (the constant at 0008C3F0 / f1), the quotient rounded to single once.
#include "cpu/decomp.h"
#include <limits>

template <class M> void d3_VectorDivide(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    // Match the lifted single-precision operations, including the positive
    // default NaN for invalid operations such as zero times infinity.
    auto single = [](double value, double a, double b) {
        if (value == value) return (float)value;
        if (a != a) return (float)a;
        if (b != b) return (float)b;
        return std::numeric_limits<float>::quiet_NaN();
    };
    const double n = d3_rf<M>(0x0008C3F0), d = ctx->fpr[1];
    const double r = single(n / d, n, d);
    auto mul = [r, single](double a) { return single(a * r, a, r); };
    const float x = mul(d3_rf<M>(v)), y = mul(d3_rf<M>(v + 4)), z = mul(d3_rf<M>(v + 8));
    ctx->fpr[1] = (double)z;
    d3_wf<M>(out, x);
    d3_wf<M>(out + 4, y);
    d3_wf<M>(out + 8, z);
}
template void d3_VectorDivide<MemDirect>(ppu_context*);
template void d3_VectorDivide<MemOverlay>(ppu_context*);
