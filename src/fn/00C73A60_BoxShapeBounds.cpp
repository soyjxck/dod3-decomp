// D3FN 00C73A60 box_shape_bounds ret=f1 depth=1
// A box shape's bounds in the world (physics library): first, if its body has moved since, the shape's own place again from
// the body's turn (a quaternion) and place; then the corners, from the half sizes and the turn's nine numbers.
//
// Shape: +2C the count of the body's moves it was made for, +30 its turn (nine numbers), +54 its place, +94 its place in
// the body, +A0 its turn there (w x y z as 0 4 8 C: x y z w), +128 the body, +16C half sizes. Body: +124 place, +130 turn,
// +140 count of moves.
#include "cpu/decomp.h"
#include "d3/v4.h"
#include <math.h>

namespace {
inline float fma1(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
inline float nms1(float a, float c, float b) { const float r = fma1(a, c, -b); return r != r ? r : -r; }      // fnmsubs
template <class M> inline V4 ld4(uint32_t ea, uint32_t n) { V4b b = {}; M::rd(ea, &b, n); return (V4)v4_swap(b); }
template <class M> inline void st(uint32_t ea, V4 v, uint32_t n) { const V4b b = v4_swap((V4b)v); M::wr(ea, &b, n); }
}  // namespace

template <class M> void d3_box_shape_bounds(ppu_context* ctx)
{
    const uint32_t shape = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const uint32_t body = M::r32(shape + 0x128);
    V4 p;                                    // place
    V4 m0, m1, m2;                           // turn, by rows
    if (body && M::r32(body + 0x140) != M::r32(shape + 0x2C)) {
        const uint32_t t = body + 0x130, l = shape + 0xA0, d = shape + 0x94;
        const float bx = d3_rf<M>(t), by = d3_rf<M>(t + 4), bz = d3_rf<M>(t + 8), bw = d3_rf<M>(t + 12);       // f4 f3 f5 f13
        const float lx = d3_rf<M>(l), ly = d3_rf<M>(l + 4), lz = d3_rf<M>(l + 8), lw = d3_rf<M>(l + 12);       // f10 f11 f0 f12
        const float px = d3_rf<M>(d), py = d3_rf<M>(d + 4), pz = d3_rf<M>(d + 8);                              // f28 f25 f29
        const float minus2 = d3_rf<M>(0x0197C788), one = d3_rf<M>(0x0197C78C), half = d3_rf<M>(0x0197C784);
        // the turns one after the other
        const float w = nms1(lz, bz, nms1(by, ly, fma1(bw, lw, -(lx * bx))));
        const float x = nms1(ly, bz, fma1(by, lz, fma1(bw, lx, lw * bx)));
        const float y = nms1(bx, lz, fma1(lx, bz, fma1(bw, ly, lw * by)));
        const float z = nms1(lx, by, fma1(bx, ly, fma1(bw, lz, lw * bz)));
        // the place, turned by the body
        const float s = fma1(bw, bw, -half), c = fma1(bz, pz, fma1(bx, px, by * py));
        const float qx = fma1(s, px, bw * fma1(by, pz, -(bz * py))), qy = fma1(s, py, bw * fma1(bz, px, -(bx * pz))),
                    qz = fma1(s, pz, bw * fma1(bx, py, -(by * px)));
        const V4 at = ld4<M>(body + 0x124, 12);
        const float ax = fma1(bx, c, qx), ay = fma1(by, c, qy), az = fma1(bz, c, qz);
        p = (V4){ (ax + ax) + at[0], (ay + ay) + at[1], (az + az) + at[2], 0.0f };
        // the nine numbers
        const float xx = x * x, xy = x * y, xz = x * z, yw = y * w, yy = y * y, zz = z * z, zw = z * w, xw = x * w, yz = y * z;
        const float a = xz + yw, b = xy + zw, e = yz + xw, xz2 = xz + xz, xy2 = xy + xy, yz2 = yz + yz;
        m0 = (V4){ fma1(yy + zz, minus2, one), fma1(zw, minus2, xy2), a + a, 0.0f };
        m1 = (V4){ b + b, fma1(zz + xx, minus2, one), fma1(xw, minus2, yz2), 0.0f };
        m2 = (V4){ fma1(yw, minus2, xz2), e + e, fma1(yy + xx, minus2, one), 0.0f };
        st<M>(shape + 0x30, m0, 12);
        st<M>(shape + 0x3C, m1, 12);
        st<M>(shape + 0x48, m2, 12);
        st<M>(shape + 0x54, p, 12);
        M::w32(shape + 0x2C, M::r32(body + 0x140));
        // a pointer target: hand back the original's f1, the second of the nine numbers (else f1 is left as it came)
        ctx->fpr[1] = (double)m0[1];
    } else {
        m0 = ld4<M>(shape + 0x30, 12);
        m1 = ld4<M>(shape + 0x3C, 12);
        m2 = ld4<M>(shape + 0x48, 12);
        p = ld4<M>(shape + 0x54, 12);
    }
    const V4 h = ld4<M>(shape + 0x16C, 12);
    const auto row = [&](V4 m) {
        const V4 k = (V4)((V4u)(h * m) & 0x7FFFFFFFu);
        return (k[0] + k[1]) + k[2];
    };
    const V4 r = { row(m0), row(m1), row(m2), 0.0f };
    st<M>(out + 12, r + p, 12);
    st<M>(out, p - r, 12);
}
template void d3_box_shape_bounds<MemDirect>(ppu_context*);
template void d3_box_shape_bounds<MemOverlay>(ppu_context*);
