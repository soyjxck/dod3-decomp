// The matrix of an actor (scale, rotation, pivot, location), as UActorComponent ticks have it inlined, in the order of
// steps the compiler chose (one number at a time, each multiply-add rounded once).
#pragma once
#include "cpu/decomp.h"

namespace d3em {
enum : uint32_t { kSine = 0x019AD65C };     // 16384 floats

inline float nmsub(float a, float c, float b)        // vnmsubfp: the rounded a*c - b with its sign turned
{
    const float d = __builtin_fmaf(a, c, -b);
    uint32_t u;
    memcpy(&u, &d, 4);
    u ^= 0x80000000u;
    float r;
    memcpy(&r, &u, 4);
    return r;
}
inline float madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }        // vmaddfp
inline float neg(float a)
{
    uint32_t u;
    memcpy(&u, &a, 4);
    u ^= 0x80000000u;
    memcpy(&a, &u, 4);
    return a;
}

// The matrix goes to `out`; `one_at`: where the caller's constant 1.0 is.
template <class M> inline void owner_matrix(uint32_t o, uint32_t out, uint32_t one_at)
{
    auto sine = [](int32_t angle) { return d3_rf<M>(kSine + ((uint32_t)angle & 0xFFFC)); };
    const int32_t pitch = (int32_t)M::r32(o + 0x60), yaw = (int32_t)M::r32(o + 0x64), roll = (int32_t)M::r32(o + 0x68);
    const float scale = d3_rf<M>(o + 0x6C);
    const float cy = sine(yaw + 0x4000), cr = sine(roll + 0x4000), sr = sine(roll), cp = sine(pitch + 0x4000), sp = sine(pitch), sy = sine(yaw);
    const float sz = d3_rf<M>(o + 0x78) * scale, sx = d3_rf<M>(o + 0x70) * scale, sY = d3_rf<M>(o + 0x74) * scale;
    const float px = d3_rf<M>(o + 0x7C), py = d3_rf<M>(o + 0x80), pz = d3_rf<M>(o + 0x84);
    const float m00 = cp * cy * sx;
    const float crcy = cr * cy, cpsx = cp * sx, cpsy = cp * sY, cpcr = cp * cr, cysz = cy * sz;
    const float m22 = cpcr * sz, crsy = cr * sy, crcysz = crcy * sz;
    const float x0 = nmsub(m00, px, d3_rf<M>(o + 0x54));
    const float srsy = sr * sy;
    const float a = crcysz * pz, b = cr * sp, c = cysz * pz;
    const float d = nmsub(cy * sp, sr, crsy);
    const float e = madd(sp * sr, sy, crcy), f = crcy * sY, g = madd(a, sp, x0), h = madd(crcy, sp, srsy);
    const float m01 = cpsx * sy, i = b * sy, j = c * sr;
    const float m10 = sY * neg(d);
    const float k = nmsub(cy, sr, i), l = cy * sY * py * sp, n = cr * sz, q = cr * sY;
    const float r = madd(f, py, j);
    const float m11 = sY * e, m02 = sx * sp;
    const float s = nmsub(l, sr, g);
    const float t = sz * h, u = cpsx * px, w = n * pz, z = q * py;
    const float aa = sY * py, ab = sz * pz;
    const float ac = madd(u, sy, r);
    const float m21 = sz * neg(k);
    const float ad = madd(z, sy, s);
    const float ae = sx * px, af = w * sp, ag = aa * sp, ah = cpsy * sr, ai = ae * sp, aj = ab * sr;
    const float m20 = neg(t);
    const float ak = nmsub(af, sy, ac), al = cpsy * py, am = ag * sr;
    const float m12 = neg(ah);
    const float an = madd(m22, pz, ai);
    const float m30 = madd(aj, sy, ad);
    const float ao = madd(am, sy, ak);
    const float ap = nmsub(al, sr, an);
    const float m31 = d3_rf<M>(o + 0x58) - ao, m32 = d3_rf<M>(o + 0x5C) - ap;
    const float row[4][3] = { { m00, m01, m02 }, { m10, m11, m12 }, { m20, m21, m22 }, { m30, m31, m32 } };
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 3; x++) d3_wf<M>(out + y * 16 + x * 4, row[y][x]);
        M::w32(out + y * 16 + 12, y < 3 ? 0 : M::r32(one_at));
    }
}

}  // namespace d3em
