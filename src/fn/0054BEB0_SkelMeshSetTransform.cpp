// D3FN 0054BEB0 SkelMeshSetTransform ret=r3,v2 unused=f1 depth=3
// USkeletalMeshComponent::SetTransformedToWorld with 0054B120 (the component's own turn, scale and place, then the mesh's
// own, times the parent's matrix) inside: the matrix, its determinant, and the same as a bone's atom (quaternion, place,
// largest scale). A component whose turn or scale is absolute goes to the lifted body.
#include "d3/v4.h"
#include "d3/vec3_exact.h"
D3_LIFTED_DECL(0054BEB0);

namespace {
using d3v::fma1;

constexpr uint32_t kTrig = 0x019AD65C;      // sines, 16384 a turn
template <class M> inline float sine(uint32_t angle) { return d3_rf<M>(kTrig + (angle & 0xFFFC)); }
template <class M> inline float cosine(uint32_t angle) { return d3_rf<M>(kTrig + ((angle + 16384) & 0xFFFC)); }
// a*c + b and -(a*c - b) with one rounding, as vmaddfp and vnmsubfp
inline float madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }
inline float nmsub(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }

// 1/sqrt(x): the estimate (exact here) and three Newton steps
inline V4 inv_sqrt(V4 x, V4 half, V4 one)
{
    V4 y = v4_rsqrt(x);
    for (int i = 0; i < 3; i++) y = v4_madd(v4_nmsub(x * y, y, one), half * y, y);
    return y;
}
inline float inv_sqrt(float x, float half, float one)
{
    float y = 1.0f / __builtin_sqrtf(x);
    for (int i = 0; i < 3; i++) y = madd(nmsub(x * y, y, one), half * y, y);
    return y;
}

// The sines and cosines of a turn and the products its matrix is made of
struct Turn {
    float xx, xy, xz, yx, yy, yz, zx, zy, zz;
    template <class M> void get(uint32_t pitch, uint32_t yaw, uint32_t roll)
    {
        const float sp = sine<M>(pitch), sy = sine<M>(yaw), sr = sine<M>(roll);
        const float cp = cosine<M>(pitch), cy = cosine<M>(yaw), cr = cosine<M>(roll);
        const float spsr = sp * sr, crsp = cr * sp;
        xx = cp * cy, xy = cp * sy, xz = sp;
        yx = -nmsub(spsr, cy, cr * sy), yy = madd(spsr, sy, cr * cy), yz = cp * sr;
        zx = madd(crsp, cy, sr * sy), zy = -nmsub(cy, sr, crsp * sy), zz = cp * cr;
    }
};

// F34738, FMatrix::Determinant
inline float determinant(V4 r0, V4 r1, V4 r2, V4 r3)
{
    const float m00 = r0[0], m01 = r0[1], m02 = r0[2], m03 = r0[3], m10 = r1[0], m11 = r1[1], m12 = r1[2], m13 = r1[3];
    const float m20 = r2[0], m21 = r2[1], m22 = r2[2], m23 = r2[3], m30 = r3[0], m31 = r3[1], m32 = r3[2], m33 = r3[3];
    const V4 a = v4_madd2((V4){m22, m02, m12, m02}, (V4){m33, m33, m33, m23}, -((V4){m23, m03, m13, m03} * (V4){m32, m32, m32, m22}));
    const float b = fma1(m12, m23, -(m13 * m22)), c = fma1(m02, m13, -(m03 * m12));
    const V4 d = v4_madd2((V4){m01, m11, m01, m01}, (V4){a[0], a[0], a[2], b}, -((V4){m21, m21, m11, m11} * (V4){a[1], a[2], a[1], a[3]}));
    const V4 e = v4_madd2((V4){m31, m31, m31, m21}, (V4){a[3], b, c, c}, d);
    return -fma1(m30, e[3], -fma1(m20, e[2], fma1(m00, e[1], -(m10 * e[0]))));
}
}  // namespace

template <class M> void d3_SkelMeshSetTransform(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint32_t flags = M::r32(self + 0x12C);
    if (flags & 0xC0) {                                 // absolute scale or turn
        D3_LIFTED(M, ctx, 0054BEB0);
        return;
    }
    const V4 zero = {0, 0, 0, 0}, ones = v4_splat(d3_rf<M>(0x0054BE54));
    const float one = ones[0], half = d3_rf<M>(0x0054BE58);

    // 0054B120: the parent's matrix, the component's turn, scale and place
    const V4 p0 = v4_ld<M>(self + 0x160), p1 = v4_ld<M>(self + 0x170), p2 = v4_ld<M>(self + 0x180);
    V4 p3 = v4_ld<M>(self + 0x190);
    if (flags & 0x100) p3 = V4_SHUF(zero, p3, 0, 1, 2, 7);      // an absolute place
    const float scale = d3_rf<M>(self + 0x1B8);
    const float sx = d3_rf<M>(self + 0x1BC) * scale, sy = d3_rf<M>(self + 0x1C0) * scale, sz = d3_rf<M>(self + 0x1C4) * scale;
    Turn t;
    t.get<M>(M::r32(self + 0x1AC), M::r32(self + 0x1B0), M::r32(self + 0x1B4));
    const V4 m1 = v4_splat(d3_rf<M>(0x0054B0C8));
    V4 r0 = v4_madd(v4_splat(sx * t.xz), p2, v4_madd(v4_splat(t.xy * sx), p1, v4_splat(t.xx * sx) * p0));
    V4 r1 = v4_madd(v4_splat(-(t.yz * sy)), p2, v4_madd(v4_splat(t.yy * sy), p1, v4_splat(t.yx * sy) * p0));
    V4 r2 = v4_madd(v4_splat(t.zz * sz), p2, v4_madd(v4_splat(t.zy * sz), p1, v4_splat(-(t.zx * sz)) * p0));
    V4 r3 = v4_madd(v4_ldsplat<M>(self + 0x1A8), p2, v4_madd(v4_ldsplat<M>(self + 0x1A4), p1, v4_ldsplat<M>(self + 0x1A0) * p0));
    r0 = v4_madd(zero, p3, r0);
    r1 = v4_madd(zero, p3, r1);
    r2 = v4_madd(zero, p3, r2);
    r3 = v4_madd(m1, p3, r3);

    const uint32_t mesh = M::r32(self + 0x1E4);
    if (mesh && !M::r32(self + 0x380) && (!M::r32(self + 0x29C) || !M::r32(self + 0x388))) {
        // the mesh's own turn and origin: (a matrix with the origin) * (the turn), then times the matrix
        Turn u;
        u.get<M>(M::r32(mesh + 0xA0), M::r32(mesh + 0xA4), M::r32(mesh + 0xA8));
        const V4 q0 = {u.xx, u.xy, u.xz, 0}, q1 = {u.yx, u.yy, -u.yz, 0}, q2 = {-u.zx, u.zy, u.zz, 0};
        const V4 q3 = {d3_rf<M>(0x01A0C494), d3_rf<M>(0x01A0C498), d3_rf<M>(0x01A0C49C), m1[0]};
        const V4 o0 = v4_ldsplat<M>(mesh + 0x94), o1 = v4_ldsplat<M>(mesh + 0x98), o2 = v4_ldsplat<M>(mesh + 0x9C);
        const V4 z0 = zero * q0;
        const V4 a0 = v4_madd(zero, q3, v4_madd(zero, q2, v4_madd(zero, q1, m1 * q0)));
        const V4 a1 = v4_madd(zero, q3, v4_madd(zero, q2, v4_madd(m1, q1, z0)));
        const V4 a2 = v4_madd(zero, q3, v4_madd(m1, q2, v4_madd(zero, q1, z0)));
        const V4 a3 = v4_madd(m1, q3, v4_madd(o2, q2, v4_madd(o1, q1, o0 * q0)));
        const auto row = [&](V4 a) {
            return v4_madd(V4_SPLAT(a, 3), r3, v4_madd(V4_SPLAT(a, 2), r2, v4_madd(V4_SPLAT(a, 1), r1, V4_SPLAT(a, 0) * r0)));
        };
        const V4 b0 = row(a0), b1 = row(a1), b2 = row(a2), b3 = row(a3);
        r0 = b0, r1 = b1, r2 = b2, r3 = b3;
    }
    r0 = v4_fix(r0), r1 = v4_fix(r1), r2 = v4_fix(r2), r3 = v4_fix(r3);
    v4_st<M>(self + 0x90, r0);
    v4_st<M>(self + 0xA0, r1);
    v4_st<M>(self + 0xB0, r2);
    v4_st<M>(self + 0xC0, r3);

    // the axes' lengths, and the axes made 1 long: lane i of c0 c1 c2 is x y z of axis i; lane 3 is of no use
    const V4 lo = V4_SHUF(r0, r1, 0, 1, 4, 5), hi = V4_SHUF(r0, r1, 2, 2, 6, 6);
    const V4 c0 = V4_SHUF(lo, r2, 0, 2, 4, 4), c1 = V4_SHUF(lo, r2, 1, 3, 5, 5), c2 = V4_SHUF(hi, r2, 0, 2, 6, 6);
    const V4 len = v4_madd(c2, c2, v4_madd(c0, c0, c1 * c1));
    const V4u big = (V4u)(len - v4_ldsplat<M>(0x0054BE50) >= zero);
    const V4 inv = v4_sel(ones, inv_sqrt(len, v4_splat(half), ones), big);
    const V4 n0 = c0 * inv, n1 = c1 * inv, n2 = c2 * inv;
    const V4 least = v4_ldsplat<M>(0x0054BE90);
    const V4u absmask = {0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u};
    const V4u there = (V4u)(v4_andc(n0, absmask) >= least) | (V4u)(v4_andc(n1, absmask) >= least) | (V4u)(v4_andc(n2, absmask) >= least);
    V4 quat;
    if (__builtin_expect(v4_bits(there) & 7, 7)) {
        // FQuat(FMatrix)
        const float two = d3_rf<M>(0x0054BE94);
        const float n00 = n0[0], n11 = n1[1], n22 = n2[2];
        const float trace = n00 + n11 + n22;
        if (trace > 0.0f) {
            const float y = inv_sqrt(trace + one, half, one), by = y * half;
            float r = 1.0f / y;
            r = r * nmsub(r, y, two);
            r = r * nmsub(r, y, two);
            r = r * nmsub(r, y, two);
            quat = (V4){n2[1], n0[2], n1[0], 0} - (V4){n1[2], n2[0], n0[1], 0};
            quat = quat * v4_splat(by);
            quat[3] = r * half;
        } else {
            const float n[3][3] = {{n0[0], n1[0], n2[0]}, {n0[1], n1[1], n2[1]}, {n0[2], n1[2], n2[2]}};
            uint32_t i = n11 > n00 ? 1 : 0;
            if (n22 > n[i][i]) i = 2;
            const uint32_t j = M::r32(0x01634A30 + i * 4), k = M::r32(0x01634A30 + j * 4);
            const float y = inv_sqrt(n[i][i] - n[j][j] - n[k][k] + one, half, one), by = y * half;
            float r = 1.0f / y;
            r = r * nmsub(r, y, two);
            r = r * nmsub(r, y, two);
            r = r * nmsub(r, y, two);
            float q[4];
            q[i] = r * half;
            q[3] = (n[j][k] - n[k][j]) * by;
            q[j] = (n[i][j] + n[j][i]) * by;
            q[k] = (n[i][k] + n[k][i]) * by;
            quat = (V4){q[0], q[1], q[2], q[3]};
        }
        quat = v4_fix(quat);
    } else {
        quat = (V4){d3_rf<M>(0x01A0C4B0), d3_rf<M>(0x01A0C4B4), d3_rf<M>(0x01A0C4B8), d3_rf<M>(0x01A0C4BC)};
    }
    v4_st<M>(self + 0x5C0, quat);
    const float most12 = len[1] - len[2] >= 0.0f ? len[1] : len[2];
    const float most = len[0] - most12 >= 0.0f ? len[0] : most12;
    v4_st<M>(self + 0x5D0, v4_sel(r3, v4_splat(__builtin_sqrtf(most)), (V4u)v4_ld<M>(0x01A57110)));
    const float det = determinant(r0, r1, r2, r3);
    M::w32(self + 0x80, det == det ? __builtin_bit_cast(uint32_t, det) : 0x7FC00000u);
    // as the original leaves them (the determinant's call keeps both): r3 the matrix (self + 0x90), v2 the block at 0x5D0
    ctx->gpr[3] += 0x90;
    M::rd((self + 0x5D0) & ~15u, &ctx->vr[2], 16);
}
template void d3_SkelMeshSetTransform<MemDirect>(ppu_context*);
template void d3_SkelMeshSetTransform<MemOverlay>(ppu_context*);
