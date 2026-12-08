// D3FN 00F34738 MatrixDeterminant ret=f1 state=wip
// FMatrix::Determinant (matrix): the 4x4 determinant by cofactors of the first row, in the original's order of
// fused steps (each fmsubs / fmadds rounded to double, then to float). A matrix with a NaN in it (seen early in levels)
// is computed again with the PPC's NaN rules, so the NaN returned has the original's bits: the first operand that
// is a NaN (A, then B, then C of A*C +- B), made quiet, its sign kept even by the negating fnmsubs; a NaN made from
// numbers (inf - inf, 0 * inf) is the positive default.
#include "d3/vec3_exact.h"
#include <string.h>

namespace {
using d3v::fma1;

struct Fast {
    static float mul(float a, float c) { return a * c; }
    static float madd(float a, float c, float b) { return fma1(a, c, b); }
    static float msub(float a, float c, float b) { return fma1(a, c, -b); }
    static float nmsub(float a, float c, float b) { return -fma1(a, c, -b); }
};

struct Ppc {
    static bool nan(float x) { return x != x; }
    static float quiet(float x)
    {
        uint32_t u;
        memcpy(&u, &x, 4);
        u |= 0x00400000;
        memcpy(&x, &u, 4);
        return x;
    }
    static float made()
    {
        const uint32_t u = 0x7FC00000;
        float x;
        memcpy(&x, &u, 4);
        return x;
    }
    static float mul(float a, float c)
    {
        if (nan(a)) return quiet(a);
        if (nan(c)) return quiet(c);
        const float r = a * c;
        return nan(r) ? made() : r;
    }
    static float fused(float a, float c, float b, float r)
    {
        if (nan(a)) return quiet(a);
        if (nan(b)) return quiet(b);
        if (nan(c)) return quiet(c);
        return nan(r) ? made() : r;
    }
    static float madd(float a, float c, float b) { return fused(a, c, b, fma1(a, c, b)); }
    static float msub(float a, float c, float b) { return fused(a, c, b, fma1(a, c, -b)); }
    static float nmsub(float a, float c, float b)
    {
        const float r = fma1(a, c, -b);
        return nan(r) ? fused(a, c, b, r) : -r;
    }
};

template <class O> float determinant(const float (&m)[4][4])
{
    const float a = O::msub(m[2][2], m[3][3], O::mul(m[2][3], m[3][2]));   // f5
    const float b = O::msub(m[0][2], m[3][3], O::mul(m[0][3], m[3][2]));   // f7
    const float c = O::msub(m[1][2], m[3][3], O::mul(m[1][3], m[3][2]));   // f1
    const float d = O::msub(m[0][2], m[2][3], O::mul(m[0][3], m[2][2]));   // f12
    const float e = O::msub(m[1][2], m[2][3], O::mul(m[1][3], m[2][2]));   // f3
    const float f = O::msub(m[0][2], m[1][3], O::mul(m[0][3], m[1][2]));   // f4
    const float p = O::msub(m[0][1], a, O::mul(m[2][1], b));               // f30
    const float q = O::msub(m[1][1], a, O::mul(m[2][1], c));               // f5
    const float r = O::msub(m[0][1], c, O::mul(m[1][1], b));               // f1
    const float s = O::msub(m[0][1], e, O::mul(m[1][1], d));               // f7
    const float t9 = O::madd(m[3][1], d, p);                               // f9
    const float t3 = O::madd(m[3][1], e, q);                               // f3
    const float t1 = O::madd(m[3][1], f, r);                               // f1
    const float t2 = O::madd(m[2][1], f, s);                               // f2
    const float u = O::msub(m[0][0], t3, O::mul(m[1][0], t9));             // f3
    const float v = O::madd(m[2][0], t1, u);                               // f1
    return O::nmsub(m[3][0], t2, v);                                       // fnmsubs: -(m30*t2 - v)
}
}  // namespace

template <class M> void d3_MatrixDeterminant(ppu_context* ctx)
{
    const uint32_t at = (uint32_t)ctx->gpr[3];
    float m[4][4];
    for (uint32_t r = 0; r < 4; r++)
        for (uint32_t c = 0; c < 4; c++) m[r][c] = d3_rf<M>(at + r * 16 + c * 4);
    float d = determinant<Fast>(m);
    if (__builtin_expect(d != d, 0)) d = determinant<Ppc>(m);
    ctx->fpr[1] = (double)d;
}
template void d3_MatrixDeterminant<MemDirect>(ppu_context*);
template void d3_MatrixDeterminant<MemOverlay>(ppu_context*);
