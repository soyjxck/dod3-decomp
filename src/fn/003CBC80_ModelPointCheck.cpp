// D3FN 003CBC80 ModelPointCheck ret=r3 unused=f1 depth=2
// UModel::PointCheck for a point without extent: which side of the BSP it is on (a volume's brush, as a rule). Each node's
// plane is brought into the world with the owner's matrix, as the original does. With an extent: the lifted body.
// f1 stays unused=, not proven: the original leaves the last node's distance there, which this body's fast path never
// works out (matching it would cost a square root a call); its callers are virtual and none is known to read it.
#include "d3/gcm.h"
#include "d3/v4.h"
#include <math.h>
D3_LIFTED_DECL(003CBC80);

namespace {
// The matrix of an actor, taken over from d3/actor_components.h (the same compiled code stands in many functions).
// A NaN as the lifted code makes it.
inline float fix(float f)
{
    if (__builtin_expect(f != f, 0)) {
        const uint32_t v = 0x7FC00000u;
        memcpy(&f, &v, 4);
    }
    return f;
}
// vmaddfp, vmulfp and vnmsubfp of one lane: one rounding
struct Quick {
    static inline float madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }
    static inline float nmsub(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }
    static inline float mul(float a, float c) { return a * c; }
};
struct Exact {      // when a NaN came up somewhere
    static inline float madd(float a, float c, float b) { return fix(__builtin_fmaf(a, c, b)); }
    static inline float nmsub(float a, float c, float b)
    {
        const float r = __builtin_fmaf(a, c, -b);
        return r != r ? fix(r) : -r;
    }
    static inline float mul(float a, float c) { return fix(a * c); }
};

inline float flipped(float f)        // the sign bit only, of a NaN too
{
    uint32_t v;
    memcpy(&v, &f, 4);
    v ^= 0x80000000u;
    memcpy(&f, &v, 4);
    return f;
}
inline float less(float a, float b)  // vsubfp; b is fixed
{
    float r = a - b;
    if (__builtin_expect(r != r, 0)) {
        uint32_t v;
        if (a != a) {
            memcpy(&v, &a, 4);
            v |= 0x00400000u;
        } else v = 0x7FC00000u;
        memcpy(&r, &v, 4);
    }
    return r;
}

// The matrix of location, rotation, scale and pre-pivot. The steps and their order are the executable's.
template <class F>
inline void matrix(float* m, const float* loc, float S, const float* s3, const float* p, float SP, float SY, float SR, float CP, float CY,
                          float CR, float one)
{
    const float sx = F::mul(s3[0], S), sy = F::mul(s3[1], S), sz = F::mul(s3[2], S);
    const float crsy = F::mul(CR, SY), crcy = F::mul(CR, CY), cysp = F::mul(CY, SP), srsy = F::mul(SR, SY);
    const float cpsx = F::mul(CP, sx), cpsy = F::mul(CP, sy);
    const float t6 = F::mul(F::mul(CP, CY), sx);
    const float t24 = F::mul(F::mul(CP, CR), sz);
    const float t25 = F::mul(cpsx, SY);
    const float t23 = F::madd(F::mul(SP, SR), SY, crcy);
    const float t28 = flipped(F::nmsub(cysp, SR, crsy));
    const float t29 = F::mul(F::mul(CR, SP), SY);
    const float t30 = F::madd(crcy, SP, srsy);
    const float t44 = flipped(F::nmsub(CY, SR, t29));
    m[0] = t6;
    m[1] = t25;
    m[2] = F::mul(sx, SP);
    m[3] = 0.0f;
    m[4] = F::mul(sy, t28);
    m[5] = F::mul(sy, t23);
    m[6] = flipped(F::mul(cpsy, SR));
    m[7] = 0.0f;
    m[8] = flipped(F::mul(sz, t30));
    m[9] = F::mul(sz, t44);
    m[10] = t24;
    m[11] = 0.0f;
    // x
    float t = F::nmsub(t6, p[0], loc[0]);
    t = F::madd(F::mul(F::mul(crcy, sz), p[2]), SP, t);
    t = F::nmsub(F::mul(F::mul(F::mul(CY, sy), p[1]), SP), SR, t);
    t = F::madd(F::mul(F::mul(CR, sy), p[1]), SY, t);
    m[12] = F::madd(F::mul(F::mul(sz, p[2]), SR), SY, t);
    // y
    t = F::mul(F::mul(F::mul(CY, sz), p[2]), SR);
    t = F::madd(F::mul(crcy, sy), p[1], t);
    t = F::madd(F::mul(cpsx, p[0]), SY, t);
    t = F::nmsub(F::mul(F::mul(F::mul(CR, sz), p[2]), SP), SY, t);
    t = F::madd(F::mul(F::mul(F::mul(sy, p[1]), SP), SR), SY, t);
    m[13] = less(loc[1], t);
    // z
    t = F::mul(F::mul(sx, p[0]), SP);
    t = F::madd(t24, p[2], t);
    t = F::nmsub(F::mul(cpsy, p[1]), SR, t);
    m[14] = less(loc[2], t);
    m[15] = one;
}


// ---- the plain scalar steps of this function: two roundings ----
inline float ma(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
inline float ms(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, -(double)b); }
inline float nms(float a, float c, float b) { return (float)-__builtin_fma((double)a, (double)c, -(double)b); }

// 00F34738: the determinant
inline float determinant(const float* m)
{
    const float m00 = m[0], m01 = m[1], m02 = m[2], m03 = m[3], m10 = m[4], m11 = m[5], m12 = m[6], m13 = m[7];
    const float m20 = m[8], m21 = m[9], m22 = m[10], m23 = m[11], m30 = m[12], m31 = m[13], m32 = m[14], m33 = m[15];
    const float f5 = ms(m22, m33, m23 * m32), f7 = ms(m02, m33, m03 * m32), f1 = ms(m12, m33, m13 * m32);
    const float f12 = ms(m02, m23, m03 * m22), f3 = ms(m12, m23, m13 * m22), f4 = ms(m02, m13, m03 * m12);
    const float a = ma(m31, f12, ms(m01, f5, m21 * f7));
    const float b = ma(m31, f3, ms(m11, f5, m21 * f1));
    const float c = ma(m31, f4, ms(m01, f1, m11 * f7));
    const float d = ma(m21, f4, ms(m01, f3, m11 * f12));
    return nms(m30, d, ma(m20, c, ms(m00, b, m10 * a)));
}

template <class M> inline void owner_matrix(uint32_t owner, float* m)
{
    const uint32_t table = 0x019AD65C;
    float loc[3], s3[3], p[3];
    for (int i = 0; i < 3; i++) {
        loc[i] = d3_rf<M>(owner + 0x54 + 4 * i);
        s3[i] = d3_rf<M>(owner + 0x70 + 4 * i);
        p[i] = d3_rf<M>(owner + 0x7C + 4 * i);
    }
    const float S = d3_rf<M>(owner + 0x6C);
    const uint32_t pitch = M::r32(owner + 0x60), yaw = M::r32(owner + 0x64), roll = M::r32(owner + 0x68);
    const float SP = d3_rf<M>(table + (pitch & 0xFFFC)), SY = d3_rf<M>(table + (yaw & 0xFFFC)), SR = d3_rf<M>(table + (roll & 0xFFFC));
    const float CP = d3_rf<M>(table + ((pitch + 0x4000) & 0xFFFC)), CY = d3_rf<M>(table + ((yaw + 0x4000) & 0xFFFC)),
                CR = d3_rf<M>(table + ((roll + 0x4000) & 0xFFFC));
    const float one = d3_rf<M>(0x003CBC70);
    matrix<Quick>(m, loc, S, s3, p, SP, SY, SR, CP, CY, CR, one);
    bool nan = false;
    for (int i = 0; i < 16; i++) nan |= m[i] != m[i];
    if (__builtin_expect(nan, 0)) matrix<Exact>(m, loc, S, s3, p, SP, SY, SR, CP, CY, CR, one);
}
}  // namespace

template <class M> void d3_ModelPointCheck(ppu_context* ctx)
{
    const uint32_t sp = (uint32_t)ctx->gpr[1], model = (uint32_t)ctx->gpr[3], result = (uint32_t)ctx->gpr[4], owner = (uint32_t)ctx->gpr[5],
                   matrix = (uint32_t)ctx->gpr[6];
    const uint64_t xy = ctx->gpr[7], exy = ctx->gpr[9];
    const uint32_t zb = (uint32_t)(ctx->gpr[8] >> 32), ez = (uint32_t)(ctx->gpr[10] >> 32);
    const bool nodes = M::r32(model + 0x44) != 0;
    const float zero = d3_rf<M>(0x003CBC40);
    const auto num = [](uint32_t v) {
        float f;
        memcpy(&f, &v, 4);
        return f;
    };
    if (nodes && !(num((uint32_t)(exy >> 32)) == zero && num((uint32_t)exy) == zero && num(ez) == zero)) return D3_LIFTED(M, ctx, 003CBC80);
    M::w64(sp + 0x50, xy);                        // the arguments' places in the caller's frame
    M::w32(sp + 0x58, zb);
    M::w32(sp + 0x68, ez);
    const float x = num((uint32_t)(xy >> 32)), y = num((uint32_t)xy), z = num(zb);
    M::w32(result + 0x14, 0);
    M::w32(result + 0x18, 0);
    M::w32(result + 0x1C, 0);
    d3_wf<M>(result + 0xC, y);
    M::w32(result + 0x10, zb);
    M::w32(result + 4, owner);
    M::w32(result + 0x20, 0);
    d3_wf<M>(result + 8, x);
    uint32_t outside = M::r32(model + 0x3DC);
    if (!nodes) {
        ctx->gpr[3] = outside;
        return;
    }
    M::w64(sp + 0x60, exy);
    float m[16];
    if (!owner || matrix) {
        const uint32_t from = owner ? matrix : 0x01A0C4C0;
        for (int i = 0; i < 16; i += 4) {
            const V4 v = v4_ld<M>(from + 4 * i);
            memcpy(m + i, &v, 16);
        }
    } else {
        owner_matrix<M>(owner, m);
    }
    const float m00 = m[0], m01 = m[1], m02 = m[2], m10 = m[4], m11 = m[5], m12 = m[6], m20 = m[8], m21 = m[9], m22 = m[10];
    const float a00 = ms(m11, m22, m12 * m21), a02 = ms(m10, m21, m11 * m20), a01 = ms(m12, m20, m10 * m22), a11 = ms(m22, m00, m20 * m02),
                a20 = ms(m01, m12, m02 * m11), a10 = ms(m21, m02, m22 * m01), a12 = ms(m20, m01, m21 * m00), a21 = ms(m02, m10, m00 * m12),
                a22 = ms(m00, m11, m01 * m10);
    const bool mirrored = !((double)determinant(m) - (double)zero >= 0.0);
    const uint32_t list = M::r32(model + 0x40);
    const float one = d3_rf<M>(0x003CBC70), tiny = d3_rf<M>(0x003CBC74), half = d3_rf<M>(0x003CBC78);
    const bool usual = one == 1.0f && half == 0.5f && zero == 0.0f;      // constants, but made calls change them
    uint32_t i, next = 0, side;
    do {
        i = next;
        const uint32_t node = list + (i << 6);
        const float X = d3_rf<M>(node), Y = d3_rf<M>(node + 4), Z = d3_rf<M>(node + 8), W = d3_rf<M>(node + 12);
        // the normal, with the transposed adjoint
        float ny = ma(Z, a21, ma(X, a01, Y * a11));
        float nx = ma(Z, a20, ma(X, a00, Y * a10));
        float nz = ma(Z, a22, ma(X, a02, Y * a12));
        const float len = ma(nz, nz, ma(nx, nx, ny * ny));
        const bool flat = (double)tiny - (double)len >= 0.0;
        // a point of the plane
        const float bx = X * W, by = Y * W, bz = Z * W;
        const float wx = ma(by, m10, ma(bz, m20, ma(bx, m00, m[12])));
        const float wy = ma(by, m11, ma(bz, m21, ma(bx, m01, m[13])));
        const float wz = ma(by, m12, ma(bz, m22, ma(bx, m02, m[14])));
        bool behind;                              // the point is behind the plane, or on it
        // Only the sign counts. The normal's length does not change it, so the division by the length is left out where
        // the distance is far from what rounding could turn round (16 times the errors of all steps together).
        const float p0 = nx * x, p1 = ny * y, p2 = nz * z, q0 = nx * wx, q1 = ny * wy, q2 = nz * wz;
        const float quick = (p0 + p1 + p2) - (q0 + q1 + q2);
        const float all = __builtin_fabsf(p0) + __builtin_fabsf(p1) + __builtin_fabsf(p2) + __builtin_fabsf(q0) + __builtin_fabsf(q1) + __builtin_fabsf(q2);
        if (__builtin_expect(usual && !flat && len < 1e30f && __builtin_fabsf(quick) > 1e-5f * all && __builtin_fabsf(quick) > 1e-20f, 1)) {
            behind = (quick < 0.0f) != mirrored;
        } else {
            const double e = 1.0 / __builtin_sqrt((double)len);
            float t = (float)((double)len * e), h = (float)(e * (double)half);
            t = (float)-__builtin_fma((double)t, e, -(double)one);
            float r = (float)__builtin_fma((double)t, (double)h, e);
            for (int k = 0; k < 2; k++) {
                t = len * r;
                h = r * half;
                r = ma(nms(t, r, one), h, r);
            }
            ny = flat ? zero : ny * r;
            nx = flat ? zero : nx * r;
            nz = flat ? zero : nz * r;
            if (mirrored) ny = -ny, nx = -nx, nz = -nz;
            const float base = ma(wz, nz, ma(wx, nx, wy * ny));
            const float at = ma(nz, z, ma(nx, x, ny * y));
            behind = at - base <= zero;
        }
        const bool was = outside != 0;
        if (behind) {
            side = 0;
            outside = was && (M::r8(node + 0x36) == 0 || (M::r8(node + 0x37) & 33) != 0);
        } else {
            side = 1;
            outside = was || (M::r8(node + 0x36) != 0 && (M::r8(node + 0x37) & 33) == 0);
        }
        next = M::r32(node + 0x24 + side * 4);
    } while (next != 0xFFFFFFFFu);
    M::w32(result + 0x24, i << 1 | side);
    ctx->gpr[3] = outside;
}
template void d3_ModelPointCheck<MemDirect>(ppu_context*);
template void d3_ModelPointCheck<MemOverlay>(ppu_context*);
