/*
 * Bones, turns and matrices of the skeletal mesh component, for several
 * functions: the sines of a turn (FRotator), a bone's matrix from its atom,
 * a bone's number from its name, and 1/sqrt(x) as the engine's vector code
 * makes it.
 *
 * USkeletalMeshComponent: +90 its matrix (4 rows), +160 its parent's, +1E4
 * the mesh, +250 TArray of the bones' atoms, 32 bytes each, +324 TArray of
 * attachments, 48 bytes each (+0 the component, +4 the bone's name, +C its
 * place, +18 pitch yaw roll, +24 its scale).
 */
#pragma once
#include "d3/v4.h"

/* a*c + b and -(a*c - b) with one rounding, as vmaddfp and vnmsubfp on lane 0 */
static inline float d3_madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }
static inline float d3_nmsub(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }

/* 1/sqrt(x): the estimate (exact here) and three Newton steps */
static inline V4 d3_inv_sqrt(V4 x, V4 half, V4 one)
{
    V4 y = v4_rsqrt(x);
    for (int i = 0; i < 3; i++) y = v4_madd(v4_nmsub(x * y, y, one), half * y, y);
    return y;
}
static inline float d3_inv_sqrt(float x, float half, float one)
{
    float y = 1.0f / __builtin_sqrtf(x);
    for (int i = 0; i < 3; i++) y = d3_madd(d3_nmsub(x * y, y, one), half * y, y);
    return y;
}

/* GMath's sines, 16384 a turn. */
template <class M> static inline float d3_sine(uint32_t angle) { return d3_rf<M>(0x019AD65C + (angle & 0xFFFC)); }
template <class M> static inline float d3_cosine(uint32_t angle) { return d3_rf<M>(0x019AD65C + ((angle + 16384) & 0xFFFC)); }

/* A turn's matrix, but yz and zx still lack their minus sign. */
struct D3Turn {
    float xx, xy, xz, yx, yy, yz, zx, zy, zz;
    template <class M> void get(uint32_t pitch, uint32_t yaw, uint32_t roll)
    {
        const float sp = d3_sine<M>(pitch), sy = d3_sine<M>(yaw), sr = d3_sine<M>(roll);
        const float cp = d3_cosine<M>(pitch), cy = d3_cosine<M>(yaw), cr = d3_cosine<M>(roll);
        const float spsr = sp * sr, crsp = cr * sp;
        xx = cp * cy, xy = cp * sy, xz = sp;
        yx = -d3_nmsub(spsr, cy, cr * sy), yy = d3_madd(spsr, sy, cr * cy), yz = cp * sr;
        zx = d3_madd(crsp, cy, sr * sy), zy = -d3_nmsub(cy, sr, crsp * sy), zz = cp * cr;
    }
};

/* FBoneAtom::ToMatrix: q the turn, t the place and the scale, one 1 1 1 1, w the mask of lane 3. */
static inline void d3_atom_matrix(V4 q, V4 t, V4 one, V4u w, V4* row)
{
    const V4 s = V4_SPLAT(t, 3), q2 = s * (q + q), sq = q * q2;
    const V4 d = v4_andc(s - (V4_SHUF(sq, sq, 1, 0, 0, 0) + V4_SHUF(sq, sq, 2, 2, 1, 0)), w);
    const V4 c = V4_SHUF(q, q, 0, 1, 0, 0) * V4_SHUF(q2, q2, 1, 2, 2, 0);      /* xy yz xz */
    const V4 e = V4_SHUF(q2, q2, 2, 0, 1, 0) * V4_SPLAT(q, 3);                 /* zw xw yw */
    const V4 p = c + e, n = c - e;
    const V4 pn = V4_SHUF(p, n, 0, 1, 4, 6), np = V4_SHUF(p, n, 2, 5, 0, 0);
    row[0] = V4_SHUF(d, pn, 0, 4, 7, 3);
    row[1] = V4_SHUF(d, pn, 6, 1, 5, 3);
    row[2] = V4_SHUF(d, np, 4, 5, 2, 3);
    row[3] = v4_sel(t, one, w);
}

/* 004C32C4, USkeletalMesh::MatchRefBone: the bone's number, -1 when there is none */
template <class M> static inline int32_t d3_match_bone(uint32_t mesh, uint64_t name)
{
    if (!name) return -1;
    const uint32_t size = M::r32(mesh + 0xF4), elements = M::r32(mesh + 0xBC);
    if (!size) return -1;
    const uint32_t heap = M::r32(mesh + 0xF0);
    uint32_t at = M::r32((heap ? heap : mesh + 0xEC) + ((uint32_t)(name >> 32) & (size - 1)) * 4);
    while (at != 0xFFFFFFFFu) {
        const uint32_t e = elements + at * 20;
        if (M::r64(e) == name) return e && e + 8 ? (int32_t)M::r32(e + 8) : -1;
        at = M::r32(e + 0xC);
    }
    return -1;
}

/* FQuat(FMatrix) for the matrix n: the identity (at 01A0C4B0) when every number is below `least`. */
template <class M> static inline V4 d3_matrix_quat(const float n[3][3], float half, float one, float two, float least)
{
    bool there = false;
    for (int i = 0; i < 9; i++) there |= __builtin_fabsf(n[i / 3][i % 3]) >= least;
    if (!there) return (V4){d3_rf<M>(0x01A0C4B0), d3_rf<M>(0x01A0C4B4), d3_rf<M>(0x01A0C4B8), d3_rf<M>(0x01A0C4BC)};
    const float trace = n[0][0] + n[1][1] + n[2][2];
    float q[4];
    if (trace > 0.0f) {
        const float y = d3_inv_sqrt(trace + one, half, one), by = y * half;
        float r = 1.0f / y;
        for (int i = 0; i < 3; i++) r = r * d3_nmsub(r, y, two);
        q[0] = (n[1][2] - n[2][1]) * by;
        q[1] = (n[2][0] - n[0][2]) * by;
        q[2] = (n[0][1] - n[1][0]) * by;
        q[3] = r * half;
    } else {
        uint32_t i = n[1][1] > n[0][0] ? 1 : 0;
        if (n[2][2] > n[i][i]) i = 2;
        const uint32_t j = M::r32(0x01634A30 + i * 4), k = M::r32(0x01634A30 + j * 4);
        const float y = d3_inv_sqrt(n[i][i] - n[j][j] - n[k][k] + one, half, one), by = y * half;
        float r = 1.0f / y;
        for (int a = 0; a < 3; a++) r = r * d3_nmsub(r, y, two);
        q[i] = r * half;
        q[3] = (n[j][k] - n[k][j]) * by;
        q[j] = (n[i][j] + n[j][i]) * by;
        q[k] = (n[i][k] + n[k][i]) * by;
    }
    return v4_fix((V4){q[0], q[1], q[2], q[3]});
}
