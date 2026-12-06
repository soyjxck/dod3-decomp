// D3FN 007684F0 ShadowView ret=r3 unused=f1,v2 depth=3
// Sets up the view a shadow is drawn from: the subject's box (r7) seen from the light (matrix r5, axis r6, projection r8),
// the tightest rectangle around it (shadow_fit.h, 00767950 without the call), then the matrices of the shadow's three or four
// depth ranges and how far they reach. 0 when the subject has no size from there.
//
// The original builds lists of the box's corners and edges on its stack, and turns the box by a matrix three times, corner by
// corner. Here the corners are lanes, and a turned box is worked out from its two outer corners: the sums only grow with
// each term, rounding included, so the smallest corner is the one with the smaller term each time.
#include "d3/shadow_fit.h"
#include "d3/vec3_exact.h"

D3_LIFTED_DECL(007684F0);

namespace {
using namespace shadow_fit;

struct Matrix { V4 r[4]; };
// a row times a matrix, or a whole matrix times one; z is the -0 the lifted code starts its sums with
inline V4 row(V4 a, const Matrix& m, V4 z)
{
    return v4_madd(V4_SPLAT(a, 3), m.r[3],
                   v4_madd(V4_SPLAT(a, 2), m.r[2], v4_madd(V4_SPLAT(a, 1), m.r[1], v4_madd(V4_SPLAT(a, 0), m.r[0], z))));
}

inline V4 vmax(V4 a, V4 b) { return v4_sel(v4_sel((V4)((V4u)a & (V4u)b), b, (V4u)(a < b)), a, (V4u)(a > b)); }
inline V4 vmin(V4 a, V4 b) { return v4_sel(v4_sel((V4)((V4u)a | (V4u)b), b, (V4u)(a > b)), a, (V4u)(a < b)); }

// FBox::TransformBy (00104450): the eight corners turned, the smallest and the largest of each number. Only the first
// three lanes mean something.
void turn_corners(V4 lo, V4 hi, const Matrix& m, V4 z, V4& low, V4& high)
{
    for (int i = 0; i < 8; i++) {
        const V4 x = V4_SPLAT(i & 4 ? hi : lo, 0), y = V4_SPLAT(i & 2 ? hi : lo, 1), w = V4_SPLAT(i & 1 ? hi : lo, 2);
        const V4 p = v4_fix(v4_madd(w, m.r[2], v4_madd(y, m.r[1], v4_madd(x, m.r[0], z))) + m.r[3]);
        low = i ? vmin(low, p) : p;
        high = i ? vmax(high, p) : p;
    }
}
inline void turn(V4 lo, V4 hi, const Matrix& m, V4 z, V4& low, V4& high)
{
    const V4 x0 = V4_SPLAT(lo, 0), x1 = V4_SPLAT(hi, 0), y0 = V4_SPLAT(lo, 1), y1 = V4_SPLAT(hi, 1), w0 = V4_SPLAT(lo, 2), w1 = V4_SPLAT(hi, 2);
    const V4u nx = (V4u)(m.r[0] < (V4){}), ny = (V4u)(m.r[1] < (V4){}), nw = (V4u)(m.r[2] < (V4){});
    low = v4_madd(v4_sel(w0, w1, nw), m.r[2], v4_madd(v4_sel(y0, y1, ny), m.r[1], v4_madd(v4_sel(x0, x1, nx), m.r[0], z))) + m.r[3];
    high = v4_madd(v4_sel(w1, w0, nw), m.r[2], v4_madd(v4_sel(y1, y0, ny), m.r[1], v4_madd(v4_sel(x1, x0, nx), m.r[0], z))) + m.r[3];
    // Which of several zeros, infinities and what is not a number: corner by corner, as the original.
    const V4 big = v4_splat(3e38f);
    const V4u fine = (V4u)(v4_andc(low, (V4u){} + 0x80000000u) < big) & (V4u)(v4_andc(high, (V4u){} + 0x80000000u) < big) &
                     (V4u)(low != (V4){}) & (V4u)(high != (V4){}) & (V4u)(lo <= hi);
    if (__builtin_expect((v4_bits(fine) & 7) != 7, 0)) turn_corners(lo, hi, m, z, low, high);
}

// The depth row and the last row of a projection that takes depths near..far to 0..1, behind the light's own projection f
// (its z and w; s = f.z * far + f.w): the two numbers that are not f's.
struct Depth { float a, b; };
inline Depth depth(float two, float span, float near_z, float s)
{
    const float r = inverse(two, span);
    return { r * s, r * -(near_z * s) };
}

template <class M> inline void put(uint32_t at, const V4 base[4], const V4 c[4], const Depth& d, float fz, float fw)
{
    const V4 two = {0, 0, d.a, fz}, three = {0, 0, d.b, fw};
    for (int i = 0; i < 4; i++) {
        const V4b b = v4_swap((V4b)v4_fix(v4_madd(V4_SPLAT(c[i], 3), three, v4_madd(V4_SPLAT(c[i], 2), two, base[i]))));
        M::wr(at + i * 16, &b, 16);
    }
}
template <class M> inline Matrix get(uint32_t at)
{
    return { { v4_ld<M>(at), v4_ld<M>(at + 16), v4_ld<M>(at + 32), v4_ld<M>(at + 48) } };
}
}  // namespace

template <class M> void d3_ShadowView(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], offset = (uint32_t)ctx->gpr[4], light = (uint32_t)ctx->gpr[5];
    const uint32_t axis = (uint32_t)ctx->gpr[6], bounds = (uint32_t)ctx->gpr[7], proj = (uint32_t)ctx->gpr[8];
    if ((self & 15) || (light & 15) || (bounds & 3) || (axis & 3) || (proj & 3)) {
        D3_LIFTED(M, ctx, 007684F0);
        return;
    }
    const float nearest = (float)ctx->fpr[1], reach = (float)ctx->fpr[2];
    const uint32_t options = M::r32((uint32_t)ctx->gpr[1] + 0x74);
    const float ox = d3_rf<M>(bounds), oy = d3_rf<M>(bounds + 4), oz = d3_rf<M>(bounds + 8);
    const float ex = d3_rf<M>(bounds + 12), ey = d3_rf<M>(bounds + 16), ez = d3_rf<M>(bounds + 20);
    for (int i = 0; i < 12; i += 4) d3_wf<M>(self + i, d3_rf<M>(offset + i));
    const uint32_t flags = (M::r32(self + 0x124) & 0x3FFFFFFFu) | options << 31;
    M::w32(self + 0x124, flags);
    M::w32(self + 0x128, 0xFFFFFFFFu);
    d3_wf<M>(self + 0x120, d3_rf<M>(bounds + 24));

    // The corners, seen from the light: 4 * (the smaller x?) + 2 * (y?) + (z?).
    const V4 lo = {ox - ex, oy - ey, oz - ez, 0}, hi = {ox + ex, oy + ey, oz + ez, 0};
    const float f0 = d3_rf<M>(0x00768480), one = d3_rf<M>(0x00768484);
    const float fx = d3_rf<M>(proj), fy = d3_rf<M>(proj + 4), fz = d3_rf<M>(proj + 8), fw = d3_rf<M>(proj + 12);
    const Matrix l = get<M>(light);
    d3v::V3 dir = d3v::rd3<M>(axis);
    alignas(32) float px[8], py[8], pz[8];
    {
        const V4 x = {hi[0], hi[0], lo[0], lo[0]}, y = {hi[1], lo[1], hi[1], lo[1]}, za = V4_SPLAT(hi, 2), zb = V4_SPLAT(lo, 2);
        V4 p[3][2];
        for (int j = 0; j < 3; j++) {
            const V4 xy = v4_madd2(x, v4_splat(l.r[0][j]), y * v4_splat(l.r[1][j])), m2 = v4_splat(l.r[2][j]), m3 = v4_splat(l.r[3][j]);
            p[j][0] = v4_madd2(za, m2, xy) + m3;
            p[j][1] = v4_madd2(zb, m2, xy) + m3;
        }
        const V4 far_away = (V4)((V4u){} + 0x7F7FFFFFu);
        for (int i = 0; i < 2; i++) {
            V4 w = p[1][i] * v4_splat(dir.y);
            w = v4_madd2(p[0][i], v4_splat(dir.x), w);
            w = v4_madd2(p[2][i], v4_splat(dir.z), w);
            w = v4_madd2(w, v4_splat(fz), v4_splat(fw));
            const V4u behind = (V4u)(w < v4_splat(f0));
            const V4 q = v4_splat(one) / w;
            for (int j = 0; j < 3; j++) p[j][i] = v4_sel(q * p[j][i], far_away, behind);
        }
        float* const out[3] = { px, py, pz };
        for (int j = 0; j < 3; j++) {           // the z of the corner's number is its lowest bit
            const V4 a = V4_SHUF(p[j][0], p[j][1], 0, 4, 1, 5), b = V4_SHUF(p[j][0], p[j][1], 2, 6, 3, 7);
            memcpy(out[j], &a, 16), memcpy(out[j] + 4, &b, 16);
        }
    }
    d3v::safe_normal(one, d3_rf<M>(0x00768488), d3_rf<M>(0x0076848C), d3_rf<M>(0x00768490), dir);

    // The tightest rectangle.
    const Constants k = constants<M>();
    const float d[3] = { dir.x, dir.y, dir.z };
    const bool middle = M::r32(0x01A13140) == 0;
    Best t = { k.big, 0, 0, {}, {}, 0, 0, false };
    {
        V8 x, y, z;
        memcpy(&x, px, 32), memcpy(&y, py, 32), memcpy(&z, pz, 32);
        Group g;
#define FIRST(v) __builtin_shufflevector(v, v, 0, 1, 3, 2, 4, 5, 7, 6)
#define SECOND(v) __builtin_shufflevector(v, v, 1, 3, 2, 0, 5, 7, 6, 4)
#define THIRD(v) __builtin_shufflevector(v, v, 0, 1, 2, 3, 0, 1, 2, 3)
#define FOURTH(v) __builtin_shufflevector(v, v, 4, 5, 6, 7, 4, 5, 6, 7)
        measure(k, d, { FIRST(x), FIRST(y), FIRST(z), SECOND(x), SECOND(y), SECOND(z) }, px, py, pz, 8, middle, g);
        choose(k, g, 8, middle, t);
        measure(k, d, { THIRD(x), THIRD(y), THIRD(z), FOURTH(x), FOURTH(y), FOURTH(z) }, px, py, pz, 8, middle, g);
        choose(k, g, 4, middle, t);
    }
    if (!t.any) {
        ctx->gpr[3] = 0;
        return;
    }
    Matrix fit;
    d3_wf<M>(self + 0x118, finish<M>(k, d, t, fit.r));
    if (!(t.area > k.least)) {
        ctx->gpr[3] = 0;
        return;
    }
    const V4 z = v4_ld<M>(0x01A57100);
    for (int i = 0; i < 4; i++) fit.r[i] = v4_fix(fit.r[i]);
    Matrix c;
    for (int i = 0; i < 4; i++) c.r[i] = row(l.r[i], fit, z);

    // The depths of the subject's box there, and the matrices that take them to 0..1.
    V4 low, high;
    turn(lo, hi, c, z, low, high);
    const float two = d3_rf<M>(0x00768498), limit = d3_rf<M>(0x00768494), deepest = high[2];
    const float start = nearest - low[2] >= 0.0f ? nearest : low[2];
    const float end0 = start + reach, end = end0 - limit >= 0.0f ? limit : end0;
    const float s = __builtin_fmaf(fz, deepest, fw), s_end = __builtin_fmaf(fz, end, fw);
    V4 base[4];
    {
        V4 a = v4_ld<M>(0x007684A0), b = v4_ld<M>(0x007684C0);
        a[3] = fx, b[3] = fy;
        for (int i = 0; i < 4; i++) base[i] = v4_madd(V4_SPLAT(c.r[i], 1), b, v4_madd(V4_SPLAT(c.r[i], 0), a, z));
    }
    put<M>(self + 0x10, base, c.r, depth(two, deepest - nearest, nearest, s), fz, fw);
    put<M>(self + 0x50, base, c.r, depth(two, deepest - start, start, s), fz, fw);
    put<M>(self + 0x90, base, c.r, depth(two, end - start, start, s_end), fz, fw);
    d3_wf<M>(self + 0x11C, nearest);
    V4 low2, high2;
    turn(lo, hi, get<M>(self + 0x50), z, low2, high2);
    d3_wf<M>(self + 0x110, high2[2]);
    if (!(flags >> 31)) turn(lo, hi, get<M>(self + 0x10), z, low2, high2);
    d3_wf<M>(self + 0x114, high2[2]);
    if (flags >> 31) {
        const float more = nmsub1(d3_rf<M>(0x0199BE9C), deepest - low[2], low[2]);
        const float start2 = nearest - more >= 0.0f ? nearest : more;
        put<M>(self + 0xD0, base, c.r, depth(two, deepest - start2, start2, s), fz, fw);
    }
    ctx->gpr[3] = 1;
}
template void d3_ShadowView<MemDirect>(ppu_context*);
template void d3_ShadowView<MemOverlay>(ppu_context*);
