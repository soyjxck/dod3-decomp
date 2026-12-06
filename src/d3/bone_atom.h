/*
 * FBoneAtom, 32 bytes: the rotation (a quaternion x y z w), the translation
 * x y z, the scale. parent * local as UE3's compiled code does it.
 */
#pragma once
#include "d3/v4.h"

/* The constants of the quaternion code. They are set up once at the start of
 * the program; loaded here so that nothing is assumed but the byte orders. */
struct D3QuatK {
    V4 conj;        /* 01A1CE00: -1 -1 -1 1 */
    V4 sx, sy, sz;  /* 01A1CE10..30: the signs of the three products */
    V4u w;          /* 01A57110: the mask of lane 3 */
    template <class M> static D3QuatK get()
    {
        D3QuatK k;
        k.conj = v4_ld<M>(0x01A1CE00);
        k.sx = v4_ld<M>(0x01A1CE10);
        k.sy = v4_ld<M>(0x01A1CE20);
        k.sz = v4_ld<M>(0x01A1CE30);
        k.w = (V4u)v4_ld<M>(0x01A57110);
        return k;
    }
};
static inline V4 d3_quat_mul(const D3QuatK& k, V4 a, V4 b)
{
    V4 r = V4_SPLAT(a, 3) * b;
    r = v4_madd(V4_SPLAT(a, 0) * V4_SHUF(b, b, 3, 2, 1, 0), k.sx, r);
    r = v4_madd(V4_SPLAT(a, 1) * V4_SHUF(b, b, 2, 3, 0, 1), k.sy, r);
    return v4_madd(V4_SPLAT(a, 2) * V4_SHUF(b, b, 1, 0, 3, 2), k.sz, r);
}
/* (r, t) = P * L. The second part of the result is added in two ways in the
 * original, with the same result: rotate(P.rot, L.t * P.scale) + P.t, and the
 * scales multiplied. */
static inline void d3_atom_mul(const D3QuatK& k, V4 pr, V4 pt, V4 lr, V4 lt, V4* r, V4* t)
{
    *r = v4_fix(d3_quat_mul(k, pr, lr));
    const V4 s = v4_andc(V4_SPLAT(pt, 3), k.w) * lt;
    const V4 q = d3_quat_mul(k, pr, s);
    const V4 v = d3_quat_mul(k, q, k.conj * pr) + pt;
    *t = v4_fix(v4_sel(v, lt * pt, k.w));
}
