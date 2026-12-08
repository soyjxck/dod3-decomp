// D3FN 00F34738 MatrixDeterminant ret=f1 state=wip
// FMatrix::Determinant (matrix): the 4x4 determinant by cofactors of the first row, in the original's order of
// fused steps (each fmsubs / fmadds rounded to double, then to float).
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
inline float msub(float a, float c, float b) { return fma1(a, c, -b); }      // fmsubs: a*c - b
}  // namespace

template <class M> void d3_MatrixDeterminant(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3];
    const auto e = [&](uint32_t r, uint32_t c) { return d3_rf<M>(m + r * 16 + c * 4); };
    const float m00 = e(0, 0), m01 = e(0, 1), m02 = e(0, 2), m03 = e(0, 3);
    const float m10 = e(1, 0), m11 = e(1, 1), m12 = e(1, 2), m13 = e(1, 3);
    const float m20 = e(2, 0), m21 = e(2, 1), m22 = e(2, 2), m23 = e(2, 3);
    const float m30 = e(3, 0), m31 = e(3, 1), m32 = e(3, 2), m33 = e(3, 3);
    const float a = msub(m22, m33, m23 * m32);       // f5
    const float b = msub(m02, m33, m03 * m32);       // f7
    const float c = msub(m12, m33, m13 * m32);       // f1
    const float d = msub(m02, m23, m03 * m22);       // f12
    const float e3 = msub(m12, m23, m13 * m22);      // f3
    const float f = msub(m02, m13, m03 * m12);       // f4
    const float p = msub(m01, a, m21 * b);           // f30
    const float q = msub(m11, a, m21 * c);           // f5
    const float r = msub(m01, c, m11 * b);           // f1
    const float s = msub(m01, e3, m11 * d);          // f7
    const float t9 = fma1(m31, d, p);                // f9
    const float t3 = fma1(m31, e3, q);               // f3
    const float t1 = fma1(m31, f, r);                // f1
    const float t2 = fma1(m21, f, s);                // f2
    const float u = msub(m00, t3, m10 * t9);         // f3
    const float v = fma1(m20, t1, u);                // f1
    ctx->fpr[1] = (double)-fma1(m30, t2, -v);        // fnmsubs: -(m30*t2 - v)
}
template void d3_MatrixDeterminant<MemDirect>(ppu_context*);
template void d3_MatrixDeterminant<MemOverlay>(ppu_context*);
