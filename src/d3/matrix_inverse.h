/*
 * The inverse of a 4x4 matrix as the compiled vector code at 005617CC makes
 * it (the engine's VectorMatrixInverse), the same steps in the same order.
 */
#pragma once
#include "d3/v4.h"

static inline void d3_matrix_inverse(const V4* m, V4 one, V4* out)
{
    const V4 zero = {0, 0, 0, 0};
    const auto p1032 = [](V4 a) { return V4_SHUF(a, a, 1, 0, 3, 2); };
    const auto p3210 = [](V4 a) { return V4_SHUF(a, a, 3, 2, 1, 0); };
    const auto p2301 = [](V4 a) { return V4_SHUF(a, a, 2, 3, 0, 1); };
    const V4 t0 = V4_SHUF(m[0], m[1], 0, 4, 2, 6), t1 = V4_SHUF(m[2], m[3], 0, 4, 2, 6);
    const V4 t2 = V4_SHUF(m[0], m[1], 1, 5, 3, 7), t3 = V4_SHUF(m[2], m[3], 1, 5, 3, 7);
    const V4 c0 = V4_SHUF(t0, t1, 0, 1, 4, 5);                                  /* 00 10 20 30 */
    const V4 c1 = V4_SHUF(t3, t2, 0, 1, 4, 5);                                  /* 21 31 01 11 */
    const V4 c2 = V4_SHUF(t0, t1, 2, 3, 6, 7), c2s = p2301(c2);                 /* 02 12 22 32 */
    const V4 c3 = V4_SHUF(t3, t2, 2, 3, 6, 7);                                  /* 23 33 03 13 */

    const V4 q23 = v4_madd(c2, c3, zero), q23a = p1032(q23), q23b = p3210(q23);
    const V4 q12 = v4_madd(c1, c2, zero), q12a = p1032(q12), q12b = p3210(q12);
    const V4 q13 = v4_madd(p2301(c1), c3, zero), q13a = p1032(q13), q13b = p3210(q13);
    const V4 q02 = v4_madd(c0, c2s, zero), q02a = p1032(q02), q02b = p3210(q02);
    const V4 q03 = v4_madd(c0, c3, zero), q03a = p1032(q03), q03b = p3210(q03);
    const V4 q01 = v4_madd(c0, c1, zero), q01a = p1032(q01), q01b = p3210(q01);

    V4 r0 = v4_madd(c1, q23b, v4_nmsub(c1, q23a, zero));
    r0 = v4_nmsub(c3, q12b, v4_madd(c3, q12a, r0));
    r0 = v4_nmsub(c2s, q13b, v4_madd(c2s, q13a, r0));
    V4 r1 = p2301(v4_madd(c0, q23b, v4_nmsub(c0, q23a, zero)));
    r1 = v4_madd(c2s, q03b, v4_nmsub(c2s, q03a, r1));
    r1 = v4_nmsub(c3, q02b, v4_madd(c3, q02a, r1));
    V4 r2 = p2301(v4_nmsub(c0, q13b, v4_madd(c0, q13a, zero)));
    r2 = v4_madd(c3, q01b, v4_nmsub(c3, q01a, r2));
    r2 = v4_nmsub(c1, q03b, v4_madd(c1, q03a, r2));
    V4 r3 = p2301(v4_nmsub(c0, q12b, v4_madd(c0, q12a, zero)));
    r3 = v4_nmsub(c2s, q01b, v4_madd(c2s, q01a, r3));
    r3 = v4_madd(c1, q02b, v4_nmsub(c1, q02a, r3));

    const V4 d = v4_madd(c0, r0, zero);
    const V4 det = (V4_SPLAT(d, 0) + V4_SPLAT(d, 1)) + (V4_SPLAT(d, 2) + V4_SPLAT(d, 3));
    const V4 rough = v4_rcp(det), better = v4_madd(v4_nmsub(det, rough, one), rough, rough);
    const V4 f = v4_sel(rough, better, (V4u)(better == better));
    out[0] = v4_fix(v4_madd(r0, f, zero));
    out[1] = v4_fix(v4_madd(r1, f, zero));
    out[2] = v4_fix(v4_madd(r2, f, zero));
    out[3] = v4_fix(v4_madd(r3, f, zero));
}
/* four rows to a word-aligned address, word by word (stvewx) */
template <class M> static inline void d3_st_rows(uint32_t ea, const V4* m)
{
    V4b b[4];
    for (int i = 0; i < 4; i++) b[i] = v4_swap((V4b)m[i]);
    M::wr(ea & ~3u, b, 64);
}
