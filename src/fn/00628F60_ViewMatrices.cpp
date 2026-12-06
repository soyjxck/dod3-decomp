// D3FN 00628F60 ViewMatrices ret=none unused=r3,f1,v2 depth=4
// The rest of FSceneView's constructor: (view). Everything that follows from its view and projection matrices: their
// product, the inverses, the view origin, the matrices without the translation, the frustum's planes, the near plane,
// the terms that turn depths into distances; and where the view lies on its render target.
//
// The view: +0 family (+C render target), +40 +44 its corner, +48 +4C, +50 +54 the target's size, +60 view matrix V,
// +A0 projection P, +16C two random numbers, +190 V without translation (TV), +1D0 TV*P, +210 its inverse, +250 the
// translation, +270 V*P, +2B0 P's inverse, +2F0 V's inverse, +330 the inverse of V*P, +370 origin, +380 frustum,
// +4A0 is there a near plane?, +4B0 near plane, +4C0 near clipping distance, +4C4 is V mirrored?, +4D0 and +4E0 terms
// for the shaders.
//
// All of the matrices are worked out first; one with a NaN in it goes to the lifted body, before anything is stored.
#include "d3/gcm.h"
#include "d3/matrix4.h"
#include "d3/frustum_planes.h"

D3_LIFTED_DECL(00628F60);

namespace {
enum : uint32_t {
    kConst = 0x00628ED0,        // in the code; read in the check, which changes constants
    kMinusZero = 0x01A57100,
    kTinyMatrix = 0x00EDCE90,   // the inverse's eps and 1
    kInverseOne = 0x00EDCF00,
    kFlipDepth = 0x01A12ACC,
    kHalfTexel = 0x01991254,
};
template <class M> inline float constant(uint32_t off, float v) { return M::overlay ? d3_rf<M>(kConst + off) : v; }
template <class M> inline void w3(uint32_t ea, V4 v)
{
    for (int i = 0; i < 3; i++) M::w32(ea + (uint32_t)i * 4, ((V4u)v)[i]);
}
inline V4 flip(V4 v, V4u sign) { return (V4)((V4u)v ^ sign); }
}  // namespace

template <class M> void d3_ViewMatrices(ppu_context* ctx)
{
    const uint32_t view = (uint32_t)ctx->gpr[3];
    if (view & 15) return D3_LIFTED(M, ctx, 00628F60);
    const V4 zero = {}, mz = M::overlay ? v4_ld<M>(kMinusZero) : v4_splat(-0.0f);
    const V4 one = v4_splat(constant<M>(0x60, 1.0f)), half = v4_splat(constant<M>(0x6C, 0.5f));
    const V4 tiny = v4_splat(constant<M>(0x68, 1e-8f));
    const V4u sign = (V4u)v4_splat(constant<M>(0x78, -0.0f));
    const V4 inv_eps = v4_splat(M::overlay ? d3_rf<M>(kTinyMatrix) : 1e-8f), inv_one = v4_splat(M::overlay ? d3_rf<M>(kInverseOne) : 1.0f);

    const matrix4::M4 V = matrix4::load<M>(view + 0x60), P = matrix4::load<M>(view + 0xA0);
    const matrix4::M4 vp = matrix4::mul(V, P, mz);
    const matrix4::M4 pi = matrix4::inverse(P, one);
    const matrix4::M4 vi = matrix4::inverse_or_nothing(V, inv_one, inv_eps);
    const matrix4::M4 vpi = matrix4::mul(pi, vi, mz);

    // the origin: V's inverse's last row; without perspective, the direction the view looks from
    V4 origin, shift = zero;
    const bool flat = P.r[3][3] >= one[0];
    if (flat) {
        const V4 m1 = v4_splat(constant<M>(0x64, -1.0f)), nz = v4_splat(-0.0f);
        const V4 d = v4_madd(m1, vi.r[2], nz);
        V4 m = v4_madd(V4_SPLAT(d, 1), V4_SPLAT(d, 1), nz);
        m = v4_madd(V4_SPLAT(d, 0), V4_SPLAT(d, 0), m);
        m = v4_madd(V4_SPLAT(d, 2), V4_SPLAT(d, 2), m);
        V4 g = v4_rsqrt(m);
        for (int i = 0; i < 3; i++) {
            const V4 a = v4_madd(m, g, nz), b = v4_madd(half, g, nz);
            g = v4_madd(v4_nmsub(a, g, one), b, g);
        }
        origin = (V4)((V4u)v4_madd(d, g, nz) & (V4u)(m > tiny));
        origin[3] = 0.0f;
    } else {
        origin = vi.r[3];
        origin[3] = one[0];
        shift = flip(origin, sign);
    }

    // V with the origin moved to 0: (translation) * V
    matrix4::M4 tv;
    {
        const V4 n = flip(shift, sign);
        const V4 a = v4_madd(one, V.r[0], mz), b = v4_madd(zero, V.r[0], mz);
        V4 c = v4_madd(V4_SPLAT(n, 0), V.r[0], mz);
        V4 r0 = v4_madd(zero, V.r[1], a), r1 = v4_madd(one, V.r[1], b), r2 = v4_madd(zero, V.r[1], b);
        c = v4_madd(V4_SPLAT(n, 1), V.r[1], c);
        r0 = v4_madd(zero, V.r[2], r0), r1 = v4_madd(zero, V.r[2], r1), r2 = v4_madd(one, V.r[2], r2);
        c = v4_madd(V4_SPLAT(n, 2), V.r[2], c);
        tv = { { v4_madd(zero, V.r[3], r0), v4_madd(zero, V.r[3], r1), v4_madd(zero, V.r[3], r2), v4_madd(one, V.r[3], c) } };
    }
    const matrix4::M4 tvp = matrix4::mul(tv, P, mz);
    const matrix4::M4 tvpi = matrix4::inverse_or_nothing(tvp, inv_one, inv_eps);
    V4u nan = matrix4::nan_lanes(vp) | matrix4::nan_lanes(pi) | matrix4::nan_lanes(vi) | matrix4::nan_lanes(vpi);
    nan |= matrix4::nan_lanes(tv) | matrix4::nan_lanes(tvp) | matrix4::nan_lanes(tvpi) | (V4u)(origin != origin);
    if (v4_bits(nan)) return D3_LIFTED(M, ctx, 00628F60);

    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x240;
    M::w32(view + 0x508, 0);
    matrix4::store<M>(view + 0x270, vp);
    matrix4::store<M>(view + 0x2B0, pi);
    matrix4::store<M>(view + 0x2F0, vi);
    matrix4::store<M>(view + 0x330, vpi);
    v4_st<M>(view + 0x370, origin);
    const float scale = constant<M>(0x70, 1.52587890625e-05f);
    D3_CALL(M, ctx, 00E99C54);
    const float ra = (float)(double)(int32_t)ctx->gpr[3] * scale;
    D3_CALL(M, ctx, 00E99C54);
    const float rb = (float)(double)(int32_t)ctx->gpr[3] * scale;
    d3_wf<M>(view + 0x16C, ra);
    d3_wf<M>(view + 0x170, rb);
    w3<M>(view + 0x250, shift);
    matrix4::store<M>(view + 0x190, tv);
    matrix4::store<M>(view + 0x1D0, tvp);
    matrix4::store<M>(view + 0x210, tvpi);

    if (!frustum::planes<M>(view + 0x380, view + 0x270, false)) {
        ctx->gpr[3] = view + 0x380;
        ctx->gpr[4] = view + 0x270;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 0016B3B8);
    }

    // the near plane
    {
        const V4 nz = v4_splat(-0.0f), n = (V4){vp.r[0][2], vp.r[1][2], vp.r[2][2], vp.r[3][2]};
        V4 m = v4_madd(V4_SPLAT(n, 1), V4_SPLAT(n, 1), nz);
        m = v4_madd(V4_SPLAT(n, 0), V4_SPLAT(n, 0), m);
        m = v4_madd(V4_SPLAT(n, 2), V4_SPLAT(n, 2), m);
        const bool is = m[0] > d3_rf<M>(kConst + 0x7C);        // 2EDBE6FE: not quite 1e-10f
        if (is) {
            V4 g = v4_rsqrt(m);
            for (int i = 0; i < 3; i++) {
                const V4 a = v4_madd(m, g, nz), b = v4_madd(half, g, nz);
                g = v4_madd(v4_nmsub(a, g, one), b, g);
            }
            V4 p = v4_fix(v4_madd(n, g, nz));
            const V4u s = sign;
            p = (V4)((V4u)p ^ (V4u){s[0], s[1], s[2], 0});
            v4_st<M>(view + 0x4B0, p);
        }
        M::w32(view + 0x4A0, is);
    }
    const float p22 = P.r[2][2], p32 = P.r[3][2];
    {
        float d = -p32 / p22;
        if (d != d) d = __builtin_nanf("");
        if ((double)constant<M>(0x80, 1e-5f) - (double)__builtin_fabsf(p22) >= 0.0) d = constant<M>(0x74, 0.0f);
        d3_wf<M>(view + 0x4C0, d);
    }
    uint32_t family = M::r32(view);
    uint32_t mirrored = 0;
    if (family && M::r32(family + 0x10)) {
        float det = matrix4::determinant(V);
        if (det != det) {
            ctx->gpr[3] = view + 0x60;
            D3_CALL(M, ctx, 00F34738);
            det = (float)ctx->fpr[1];
        }
        uint32_t bits;
        memcpy(&bits, &det, 4);
        mirrored = bits >> 31;
    }
    M::w32(view + 0x4C4, mirrored);

    // what turns a depth into a distance
    {
        const V4 nz = v4_splat(-0.0f), two = v4_splat(constant<M>(0x84, 2.0f));
        V4 z = v4_splat(p22), d = v4_splat(p32);
        if (M::r32(kFlipDepth)) {
            z = one - z;
            d = flip(d, sign);
        }
        V4 e = v4_rcp(d);
        for (int i = 0; i < 3; i++) e = v4_madd(e, v4_nmsub(e, d, two), nz);
        e = v4_fix(e);
        const V4 f = v4_fix(v4_fix(v4_madd(e, z, nz)) - tiny);
        M::w32(view + 0x4D0, ((V4u)d)[0]);
        M::w32(view + 0x4D4, ((V4u)z)[0]);
        M::w32(view + 0x4D8, ((V4u)e)[0]);
        M::w32(view + 0x4DC, ((V4u)f)[0]);
    }

    M::w32(view + 0x48, 0);
    M::w32(view + 0x4C, 0);
    for (uint32_t i = 0; i < 2; i++) {          // the target's width and height
        const uint32_t target = M::r32(family + 0xC);
        ctx->gpr[3] = target;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(target) + 0xC + i * 4)));
        M::w32(view + 0x50 + i * 4, (uint32_t)ctx->gpr[3]);
        family = M::r32(view);
    }
    const float width = (float)(int32_t)M::r32(view + 0x50), height = (float)(int32_t)ctx->gpr[3];
    const float w = d3_rf<M>(view + 0x40), h = d3_rf<M>(view + 0x44), texel = d3_rf<M>(kHalfTexel);
    const float x = (float)(int32_t)M::r32(view + 0x48), y = (float)(int32_t)M::r32(view + 0x4C);
    const float hf = half[0];
    d3_wf<M>(view + 0x4E0, w / width * hf);
    d3_wf<M>(view + 0x4E4, h / height * constant<M>(0x88, -0.5f));
    d3_wf<M>(view + 0x4E8, (d3v::fma1(h, hf, texel) + y) / height);
    d3_wf<M>(view + 0x4EC, (d3v::fma1(w, hf, texel) + x) / width);
    ctx->gpr[1] = sp;
}
template void d3_ViewMatrices<MemDirect>(ppu_context*);
template void d3_ViewMatrices<MemOverlay>(ppu_context*);
