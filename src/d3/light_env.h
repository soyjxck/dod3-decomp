/*
 * FDynamicLightEnvironmentState: what a moving thing is lit by, kept for each
 * light environment component and worked over every frame.
 *
 * +000 the component           +470 +500 the light last handed to the lights
 * +004 bounds (sphere and box)        (two FSHVectorRGB), +590 the shadow
 *      at 4 centre, 10 extent,        light last handed over (12 floats)
 *      1C radius               +44C +1AC the dominant light's shadow factor
 * +020 the last centre         +5C0 the shadow light
 * +02C lighting channels       +5C4 bits
 * +030 the owner's package     +5C8 sample points (TArray of FVector)
 * +050 when it was last made   +6xx lists
 * +05C the centre at that time
 * +068 the shadow factor handed over
 * +080 +110 the light now (two FSHVectorRGB: 9 vectors each)
 * +1A0 the shadow light now (a direction and 9 floats)
 * +1D0 +260 the static lights' light, +320 +3B0 +440 what "now" moves to
 *
 * UDynamicLightEnvironmentComponent: +4C owner, +60 dominant light, +64
 * affected components, +68 how many, +80 speed of change by distance, +84
 * number of sample points, +88 scale of the bounds, +C0 bits, +DC +E0
 * distances, +E8 how the bounds are found (and +EC them, given by hand).
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"
#include "d3/light_volume.h"

namespace d3le {
typedef float V8 __attribute__((vector_size(32)));
typedef uint32_t V8u __attribute__((vector_size(32)));
typedef uint8_t V8b __attribute__((vector_size(32)));

inline V8b swap8(V8b b)
{
    return __builtin_shufflevector(b, b, 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12, 19, 18, 17, 16, 23, 22, 21, 20, 27,
                                   26, 25, 24, 31, 30, 29, 28);
}
template <class M> inline V8 ld8(uint32_t ea)
{
    V8b b;
    M::rd(ea, &b, 32);
    return (V8)swap8(b);
}
template <class M> inline void st8(uint32_t ea, V8 v)
{
    const V8b b = swap8((V8b)v);
    M::wr(ea, &b, 32);
}
inline V8 fix8(V8 a)
{
    const V8u nan = (V8u)(a != a);
    return (V8)(((V8u)a & ~nan) | (0x7FC00000u & nan));
}
inline V8 splat8(float f) { return (V8){f, f, f, f, f, f, f, f}; }
inline float fix1(float f) { return f != f ? __builtin_nanf("") : f; }
inline float madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }     /* vmaddfp: one rounding */

/* UWorld::GetWorldInfo(false)->TimeSeconds: 00645260 of the world. */
template <class M> inline float world_time()
{
    const uint32_t world = M::r32(0x0199B880);
    return d3_rf<M>(M::r32(M::r32(M::r32(world + 0x50) + 0x3C)) + 0x3C8);
}

/* 001BC730: the light now, moved towards what it is to be. f1 the frame's time, f2 how long the whole change takes. */
template <class M> inline void interpolate(uint32_t state, float f1, float f2)
{
    const float now = world_time<M>();
    const float small = d3_rf<M>(0x001BC6F0), two = d3_rf<M>(0x001BC6F4), one = d3_rf<M>(0x001BC6F8);
    float left = (d3_rf<M>(state + 0x50) + f2) - now;
    if (small - left >= 0.0f) left = small;
    float r = 1.0f / left;
    for (int i = 0; i < 3; i++) r = r * -madd(r, left, -two);
    const float wish = r * f1;
    const float alpha = 0.0f > wish ? 0.0f : one > wish ? wish : one;
    const float keep = one - alpha;
    const V8 k = splat8(keep), a = splat8(alpha);
    for (uint32_t i = 0; i < 18 * 16; i += 32)
        st8<M>(state + 0x80 + i, fix8(ld8<M>(state + 0x80 + i) * k + ld8<M>(state + 0x320 + i) * a));

    const float x = d3_rf<M>(state + 0x20), y = d3_rf<M>(state + 0x24), z = d3_rf<M>(state + 0x28);
    const float dy = d3_rf<M>(state + 0x60) - y, dx = d3_rf<M>(state + 0x5C) - x, dz = d3_rf<M>(state + 0x64) - z;
    const float moved = __builtin_sqrtf(d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy)));
    const float shadow = fix1(madd(d3_rf<M>(state + 0x1AC), keep, alpha * d3_rf<M>(state + 0x44C)));
    float beta = moved * d3_rf<M>(M::r32(state) + 0x80);
    if (beta - one >= 0.0f) beta = one;
    const float stay = one - beta;
    d3_wf<M>(state + 0x5C, x);
    d3_wf<M>(state + 0x60, y);
    d3_wf<M>(state + 0x64, z);
    const V4 b4 = v4_splat(beta), s4 = v4_splat(stay);
    V4 v0 = v4_fix(v4_madd(v4_ld<M>(state + 0x1A0), s4, v4_ld<M>(state + 0x440) * b4));
    v0[3] = shadow;
    v4_st<M>(state + 0x1A0, v0);
    st8<M>(state + 0x1B0, fix8(__builtin_shufflevector(v4_madd(v4_ld<M>(state + 0x1B0), s4, v4_ld<M>(state + 0x450) * b4),
                                                      v4_madd(v4_ld<M>(state + 0x1C0), s4, v4_ld<M>(state + 0x460) * b4), 0, 1, 2, 3, 4, 5, 6, 7)));
}

/* Bounds (FBoxSphereBounds) in two registers: centre and the extent's x, extent and radius. */
struct Bounds {
    V4 a, b;
};
template <class M> inline V4 ldu(uint32_t ea)
{
    V4b b;
    M::rd(ea, &b, 16);
    return (V4)v4_swap(b);
}
template <class M> inline void stu(uint32_t ea, V4 v)
{
    const V4b b = v4_swap((V4b)v);
    M::wr(ea, &b, 16);
}
template <class M> inline Bounds load_bounds(uint32_t ea) { return {ldu<M>(ea), ldu<M>(ea + 12)}; }
inline V4 pick(V4 test, V4 yes, V4 no) { return v4_sel(no, yes, (V4u)(test >= (V4){0, 0, 0, 0})); }    /* fsel */

/* FBoxSphereBounds + FBoxSphereBounds, with the engine's order of steps. */
template <class M> inline Bounds add(const Bounds& p, const Bounds& q)
{
    const float half = d3_rf<M>(0x001C2078);
    const V4 pmin = p.a - p.b, pmax = p.a + p.b, qmin = q.a - q.b, qmax = q.a + q.b;
    const V4 t = pmin - pmax;
    V4 lo = pick(t, pmax, pmin), hi = pick(t, pmin, pmax);
    const V4 lo1 = pick(lo - qmin, qmin, lo), hi1 = pick(hi - qmin, hi, qmin);
    lo = pick(lo1 - qmax, qmax, lo1);
    hi = pick(hi1 - qmax, hi1, qmax);
    V4 e = (hi - lo) * v4_splat(half);
    V4 c = lo + e;
    const V4 dp = p.a - c, dq = q.a - c;
    const float len = __builtin_sqrtf(d3v::fma1(e[2], e[2], d3v::fma1(e[0], e[0], e[1] * e[1])));
    const float r1 = __builtin_sqrtf(d3v::fma1(dp[2], dp[2], d3v::fma1(dp[0], dp[0], dp[1] * dp[1]))) + p.b[3];
    const float r2 = __builtin_sqrtf(d3v::fma1(dq[2], dq[2], d3v::fma1(dq[0], dq[0], dq[1] * dq[1]))) + q.b[3];
    const float r = d3v::pick(r1 - r2, r1, r2);
    c[3] = e[0];
    e[3] = d3v::pick(len - r, r, len);
    return {c, e};
}

/* 002DF320 */
template <class M> inline bool owner_hidden(uint32_t actor)
{
    const uint32_t f = M::r32(actor + 0xB4);
    return f & 0x1800 || !(f & 0x4000);
}
/* 001951F8, UPrimitiveComponent::ShouldComponentAddToScene */
template <class M> inline uint32_t adds_to_scene(uint32_t c)
{
    const uint32_t f = M::r32(c + 0x128);
    bool game = false, editor = false, detail, allowed;
    if (!(f & 0x10000000)) {
        const uint32_t owner = M::r32(c + 0x4C);
        game = !owner || !owner_hidden<M>(owner);
    }
    if (!(f & 0x20000000)) {
        const uint32_t owner = M::r32(c + 0x4C);
        editor = !owner || !(M::r32(owner + 0xAC) & 0x20000000) || f & 0x02000000;
    }
    detail = (int32_t)M::r8(c + 0x122) <= (int32_t)M::r32(0x01A12D8C);
    if (M::r32(0x01A12ADC) == 0 && M::r32(0x019BD78C) == 0) allowed = true;
    else allowed = M::r32(c + 0x12C) >> 4 & 1;
    if (!detail || !allowed) return 0;
    const uint32_t in_game = M::r32(0x019BD6DC);
    if (in_game ? editor : game) return 1;
    return f >> 4 & 1;
}
/* Is the object of this class, or one derived from it? */
template <class M> inline bool is_a(uint32_t object, uint32_t cls)
{
    for (uint32_t k = M::r32(object + 0x34); k; k = M::r32(k + 0x40))
        if (k == cls) return true;
    return false;
}

/* Set around a call that the tick has already found to be a rare one: the called body then need not look again. */
inline thread_local bool t_rare = false;
inline bool known_rare()
{
    const bool b = t_rare;
    t_rare = false;
    return b;
}

/* A call made from a frame `room` bytes below the one that this body was entered with. */
template <class M> inline uint32_t call_at(ppu_context* ctx, uint32_t code, uint32_t room)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - room;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    return (uint32_t)ctx->gpr[3];
}

/* 001C2088: the bounds, channels and package of what is lit, and whether any of it is in the scene (*shown). False when
 * something rare is to be done, with nothing written yet: call the original then. depth: the stack below the entry's that
 * the original's frame starts at. */
template <class M> inline bool update_owner(ppu_context* ctx, uint32_t state, uint32_t depth, uint32_t* shown)
{
    const uint32_t comp = M::r32(state), owner = M::r32(comp + 0x4C);
    if (M::r32(state + 0x5CC) != M::r32(comp + 0x84)) return false;                 /* new sample points */
    const uint32_t flags = M::r32(comp + 0xC0);
    uint32_t method = M::r8(comp + 0xE8);
    Bounds b = {};
    uint32_t channels = 0;
    bool of_owner = false, set = false;
    if (owner && (method == 0 || (method == 1 && !(flags & 0x00080000)))) {
        const int32_t n = (int32_t)M::r32(owner + 0x40);
        const uint32_t list = M::r32(owner + 0x3C);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t c = M::r32(list + (uint32_t)i * 4);
            if (c && !(M::r32(c + 0x50) & 0x80000000)) return false;                /* one to attach */
        }
        const int32_t all = (int32_t)M::r32(owner + 0x4C);
        const uint32_t alist = M::r32(owner + 0x48);
        uint32_t cls = 0;
        channels = 0x80000000;
        for (int32_t i = 0; i < all; i++) {
            const uint32_t c = M::r32(alist + (uint32_t)i * 4);
            if (!c) continue;
            if (!cls && !(cls = M::r32(0x01990DD4))) return false;                   /* PrimitiveComponent's class, not made yet */
            if (!is_a<M>(c, cls) || M::r32(c + 0xFC) != comp) continue;
            const Bounds q = load_bounds<M>(c + 0x5C);
            const uint32_t ch = M::r32(c + 0x144);
            b = set ? add<M>(b, q) : q;
            channels = set ? channels | ch : ch;
            set = true;
        }
        of_owner = true;
        uint32_t outer = owner;
        while (const uint32_t next = M::r32(outer + 0x28)) outer = next;
        M::w32(state + 0x2C, channels);
        M::w32(state + 0x30, outer);
    }
    if (method == 1) {
        b = load_bounds<M>(comp + 0xEC);
        of_owner = true;
    } else if (method == 2) {
        const int32_t n = (int32_t)M::r32(comp + 0x68);
        if (n > 0) {
            const uint32_t list = M::r32(comp + 0x64);
            set = false;
            for (int32_t i = 0; i < n; i++) {
                const uint32_t c = M::r32(list + (uint32_t)i * 4);
                if (!c) continue;
                const Bounds q = load_bounds<M>(c + 0x5C);
                const uint32_t ch = M::r32(c + 0x144);
                b = set ? add<M>(b, q) : q;
                channels = set ? channels | ch : ch;
                set = true;
            }
            if (set) {
                of_owner = true;
                M::w32(state + 0x2C, channels);
            }
        } else {
            const V4u ones = {0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000};
            b = {(V4){0, 0, 0, 1}, (V4)ones};
            of_owner = true;
            M::w32(state + 0x2C, M::r32(state + 0x2C) | 0x7FFFFFFF);
        }
    }
    if (!of_owner) b = load_bounds<M>(state + 4);
    b.b = b.b * v4_splat(d3_rf<M>(comp + 0x88));
    stu<M>(state + 4, b.a);
    stu<M>(state + 0x10, b.b);
    if (flags & 0x00080000) M::w32(state + 0x2C, M::r32(comp + 0x108));
    for (uint32_t i = 0; i < 12; i += 4) d3_wf<M>(state + 0x20 + i, b.a[i / 4]);

    uint32_t r3 = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(comp + 0x68); i++) {
        const uint32_t c = M::r32(M::r32(comp + 0x64) + (uint32_t)i * 4);
        if (!c || r3) continue;
        const uint32_t code = M::r32(M::r32(M::r32(comp) + 0x168));
        if (code == 0x001C5080) {
            const uint32_t inner = M::r32(M::r32(M::r32(c) + 0x250));
            if (inner == 0x001951F8) r3 = adds_to_scene<M>(c);
            else {
                ctx->gpr[3] = c;
                r3 = call_at<M>(ctx, inner, depth + 0x270 + 0x70);
            }
        } else {
            ctx->gpr[3] = comp;
            ctx->gpr[4] = c;
            r3 = call_at<M>(ctx, code, depth + 0x270);
        }
    }
    *shown = r3;
    return true;
}

template <class M> inline V8 ld44(uint32_t lo, uint32_t hi)
{
    V4b a, b;
    M::rd(lo, &a, 16);
    M::rd(hi, &b, 16);
    return (V8)swap8(__builtin_shufflevector(a, b, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
                                             24, 25, 26, 27, 28, 29, 30, 31));
}
#define D3LE_SHUF8(a, b, i, j, k, l) __builtin_shufflevector(a, b, i, j, k, l, (i) + 4, (j) + 4, (k) + 4, (l) + 4)
/* 001B50A0 twice: how far the light now (with the static lights') is from what the lights were last given: the sum of the
 * squared differences of both FSHVectorRGBs. */
template <class M> inline void light_distance(uint32_t state, float* d1, float* d2)
{
    V8 sum = {};
    for (uint32_t i = 0; i < 48; i += 16) {
        V8 q[3];
        for (uint32_t c = 0; c < 3; c++) {
            const uint32_t at = state + i + c * 48;
            const V8 d = (ld44<M>(at + 0x80, at + 0x110) + ld44<M>(at + 0x1D0, at + 0x260)) - ld44<M>(at + 0x470, at + 0x500);
            q[c] = d * d;
        }
        const V8 ab = D3LE_SHUF8(q[0], q[1], 0, 1, 8, 9) + D3LE_SHUF8(q[0], q[1], 2, 3, 10, 11);
        const V8 cc = q[2] + D3LE_SHUF8(q[2], q[2], 2, 3, 0, 1);
        sum = sum + (D3LE_SHUF8(ab, cc, 0, 2, 8, 8) + D3LE_SHUF8(ab, cc, 1, 3, 9, 9));
    }
    *d1 = (sum[0] + sum[1]) + sum[2];
    *d2 = (sum[4] + sum[5]) + sum[6];
}
inline float absf(float x) { return __builtin_fabsf(x); }

/* 00F38638 */
template <class M> inline float brightness(float r, float g, float b)
{
    return d3v::fma1(b, d3_rf<M>(0x00102FF0), d3v::fma1(r, d3_rf<M>(0x00102FE8), g * d3_rf<M>(0x00102FEC)));
}

/* 001B6448, CreateEnvironmentLightList: hands the light on to the lights, where it changed enough. False when it did, with
 * nothing written yet: call the original then. depth as above. */
template <class M> inline bool hand_over(ppu_context* ctx, uint32_t state, uint32_t light, float factor, uint32_t force, uint32_t depth)
{
    if (force || M::r32(state + 0x5C0)) return false;                /* a shadow light: none was ever seen */
    const uint32_t comp = M::r32(state), flags = M::r32(comp + 0xC0);
    if (M::r8(0x01A125B0) == 0) return false;                        /* a constant not set yet */

    /* has the light changed? */
    float d1, d2;
    light_distance<M>(state, &d1, &d2);
    const float limit = d3_rf<M>(0x01A125B8), little = d3_rf<M>(0x001B6410);
    if (limit < d1 || limit < d2) return false;
    const float far_at = d3_rf<M>(comp + 0xDC);
    if (absf(factor - d3_rf<M>(state + 0x68)) > far_at * little) return false;
    uint32_t dominant = factor >= far_at ? 0 : light;
    if (M::r32(0x01A103E4)) {
        const uint32_t only = M::r32(0x01A103F4);
        if (only == 0 || only == comp) dominant = 0;
    }
    if (dominant != M::r32(comp + 0x60)) return false;

    /* has the shadow's light? */
    d3v::V3 dir = {d3_rf<M>(state + 0x1A0), d3_rf<M>(state + 0x1A4), d3_rf<M>(state + 0x1A8)};
    float r = d3_rf<M>(state + 0x1C0), g = d3_rf<M>(state + 0x1C4), b = d3_rf<M>(state + 0x1C8);
    if (flags & 0x40000000) {
        const float sr = d3_rf<M>(state + 0x310), sg = d3_rf<M>(state + 0x314), sb = d3_rf<M>(state + 0x318);
        if (!(brightness<M>(sr, sg, sb) <= brightness<M>(r, g, b)))
            dir = {d3_rf<M>(state + 0x2F0), d3_rf<M>(state + 0x2F4), d3_rf<M>(state + 0x2F8)};
        r = r + sr;
        g = g + sg;
        b = b + sb;
    }
    const float one = d3_rf<M>(0x001B6400), zero = d3_rf<M>(0x001B6408), half = d3_rf<M>(0x001B640C);
    d3v::safe_normal(one, d3_rf<M>(0x001B6404), zero, half, dir);
    const d3v::V3 last = {d3_rf<M>(state + 0x590), d3_rf<M>(state + 0x594), d3_rf<M>(state + 0x598)};
    const float along = d3v::fma1(dir.z, last.z, d3v::fma1(dir.x, last.x, dir.y * last.y));
    if (along < d3_rf<M>(0x001B6414)) return false;
    const float k0 = d3_rf<M>(0x001B6418), k1 = d3_rf<M>(0x001B641C), k2 = d3_rf<M>(0x001B6420);
    const float l1 = d3v::fma1(b, k2, d3v::fma1(r, k0, g * k1));
    const float l2 = d3v::fma1(d3_rf<M>(state + 0x5B8), k2, d3v::fma1(d3_rf<M>(state + 0x5B0), k0, d3_rf<M>(state + 0x5B4) * k1));
    if (absf(l1 - l2) > little) return false;

    /* the shadow's strength, for those who show it */
    const float near_at = d3_rf<M>(comp + 0xE0);
    const float span = far_at - near_at;
    float t = (factor - near_at) * (one / d3v::pick(span - one, span, one));
    {
        const double over = (double)t - (double)one, under = (double)t - (double)zero;
        t = over >= 0.0 ? one : t;
        t = under >= 0.0 ? t : zero;
    }
    const float a = d3_rf<M>(state + 0x1AC);
    const float cube = a * a * a, rest = -d3v::fma1(t * t, t, -one);
    const float strength = d3v::pick(cube - rest, rest, cube);
    const float given = d3_rf<M>(comp + 0x5C);
    bool fade;
    if (flags & 0x08000000) {
        const float was = d3_rf<M>(state + 0x59C);
        fade = absf(strength - was) > little || absf(given - was) > little;
    } else fade = !(given >= one);
    const uint64_t sp = ctx->gpr[1];
    const uint32_t frame = (uint32_t)sp - depth - 0x850;
    if (fade) {
        d3_wf<M>(state + 0x59C, strength);
        d3_wf<M>(comp + 0x5C, strength);
        ctx->gpr[1] = sp - depth - 0x850;
        for (int32_t i = 0; i < (int32_t)M::r32(comp + 0x68); i++) {
            const uint32_t c = M::r32(M::r32(comp + 0x64) + (uint32_t)i * 4);
            if (!c || !(M::r32(c + 0x50) & 0x80000000)) continue;
            const uint32_t proxy = M::r32(c + 0x78);
            if (!proxy) continue;
            if (M::r32(0x01A12A2C) == 0) {                           /* no render thread */
                d3_wf<M>(proxy + 0xC0, strength);
                continue;
            }
            const uint32_t ring = 0x01A12A10;                        /* a render command: 12 bytes of the ring buffer */
            ctx->gpr[3] = frame + 1264;
            ctx->gpr[4] = ring;
            ctx->gpr[5] = 12;
            D3_CALL(M, ctx, 000B4474);
            uint32_t to = M::r32(frame + 1268);
            const uint32_t room = M::r32(frame + 1272) - to;
            uint32_t which = frame + 1264;
            if (room < 12) {                                         /* the ring's end: fill it, and take the start */
                if (to) {
                    M::w32(to, 0x01639F24);
                    M::w32(to + 4, room);
                }
                ctx->gpr[3] = frame + 1264;
                D3_CALL(M, ctx, 000B44F4);
                which = frame + 1276;
                ctx->gpr[3] = which;
                ctx->gpr[4] = ring;
                ctx->gpr[5] = 12;
                D3_CALL(M, ctx, 000B4474);
                to = M::r32(which + 4);
            }
            if (to) {
                M::w32(to, 0x016535B8);
                M::w32(to + 4, M::r32(c + 0x78));
                d3_wf<M>(to + 8, strength);
            }
            ctx->gpr[3] = which;
            D3_CALL(M, ctx, 000B4520);
            if (which != frame + 1264) {
                ctx->gpr[3] = frame + 1264;
                D3_CALL(M, ctx, 000B4520);
            }
        }
        ctx->gpr[1] = sp;
    }

    return true;
}

/* ---- spherical harmonics, three bands: FSHVector (3 vectors), FSHVectorRGB (9) ---- */
/* the sum of the products of two FSHVectors (stvewx of lane 0, in the original's order) */
inline float sh_dot(const V4 a[3], const V4 b[3])
{
    V4 s = {0, 0, 0, 0};
    for (int i = 0; i < 3; i++) {
        const V4 q = a[i] * b[i];
        const V4 h = q + V4_SHUF(q, q, 2, 3, 0, 1);
        s = s + (h + V4_SHUF(h, h, 1, 2, 3, 0));
    }
    return fix1(s[0]);
}
/* 001B5500: an RGB light as a colour of one basis function (the fourth: one over the function's own size) */
template <class M> inline void sh_colour(const V4 sh[9], const V4 basis[3], float out[4])
{
    const float r = sh_dot(sh, basis), g = sh_dot(sh + 3, basis), b = sh_dot(sh + 6, basis);
    const float k = d3_rf<M>(0x001B3910) / sh_dot(basis, basis), zero = d3_rf<M>(0x001B3914);
    out[0] = d3v::pick(k * r, k * r, zero);
    out[1] = d3v::pick(k * g, k * g, zero);
    out[2] = d3v::pick(k * b, k * b, zero);
    out[3] = k;
}
/* 00106288, FSHVector::AmbientFunction: a static, made the first time */
template <class M> inline void sh_ambient(ppu_context* ctx, V4 out[3])
{
    if (M::r8(0x01A0FD40) == 0) {
        ctx->gpr[3] = (uint32_t)ctx->gpr[1] + 0x80;
        D3_CALL(M, ctx, 00106288);
    }
    for (uint32_t i = 0; i < 3; i++) out[i] = v4_ld<M>(0x01A0FD50 + i * 16);
}
/* 00F38780: an FSHVectorRGB's brightness */
template <class M> inline void sh_luminance(const V4 sh[9], V4 lum[3])
{
    const V4 k0 = v4_splat(d3_rf<M>(0x00102FE8)), k1 = v4_splat(d3_rf<M>(0x00102FEC)), k2 = v4_splat(d3_rf<M>(0x00102FF0));
    for (int i = 0; i < 3; i++) lum[i] = (sh[i] * k0 + sh[3 + i] * k1) + sh[6 + i] * k2;
}
/* 001B56D0: takes the strongest direction's light out of sh: where from (dir), its colour. 0: there is none. 1: taken.
 * 2: light from exactly the side, or NaNs, nothing done yet: call the original. */
template <class M> inline int sh_take_dominant(ppu_context* ctx, V4 sh[9], float strength, float dir[3], float colour[4])
{
    V4 lum[3];
    sh_luminance<M>(sh, lum);
    const float y = fix1(lum[0][1]), z = fix1(lum[0][2]), x = fix1(lum[0][3]);
    dir[0] = -x;
    dir[1] = -y;
    dir[2] = z;
    const float m = d3v::fma1(z, z, x * x + y * y);
    if (m != m) return 2;                                                /* NaNs: their signs are the original's to choose */
    if (m < d3_rf<M>(0x001B5680)) return 0;
    if (!(m <= d3_rf<M>(0x001B5684))) {
        if (z == d3_rf<M>(0x001B5688)) return 2;
        const float half = d3_rf<M>(0x001B568C), one = d3_rf<M>(0x001B5690);
        const double e = 1.0 / sqrt((double)m);
        float p = (float)((double)m * e), q = (float)((double)half * e);
        p = (float)-fma((double)p, e, -(double)one);
        float n = (float)fma((double)p, (double)q, e);
        for (int i = 0; i < 2; i++) {
            p = -d3v::fma1(m * n, n, -one);
            n = d3v::fma1(p, half * n, n);
        }
        dir[0] = -(x * n);
        dir[1] = -(y * n);
        dir[2] = z * n;
    }
    V4 basis[3];
    d3_sh_basis<M>(ctx, dir[0], dir[1], dir[2], basis);
    sh_colour<M>(sh, basis, colour);
    for (int i = 0; i < 4; i++) colour[i] = colour[i] * strength;
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < 3; i++) sh[c * 3 + i] = sh[c * 3 + i] - basis[i] * v4_splat(colour[c]);
    return 1;
}

/* The shadow's light out of sh, at `to`: where from, its colour, and its colour with what is left. at: sh's place on the
 * guest's stack, for the original in the rare case. The stack pointer is the caller's frame. */
template <class M> inline void take_shadow_light(ppu_context* ctx, V4 sh[9], uint32_t at, uint32_t to, float strength, float zero)
{
    float dir[3], colour[4];
    int taken = sh_take_dominant<M>(ctx, sh, strength, dir, colour);
    if (taken == 2) {
        for (uint32_t i = 0; i < 9; i++) v4_st<M>(at + i * 16, v4_fix(sh[i]));
        ctx->gpr[3] = at;
        ctx->gpr[4] = to;
        ctx->gpr[5] = to + 16;
        ctx->fpr[1] = strength;
        D3_CALL(M, ctx, 001B56D0);
        taken = (uint32_t)ctx->gpr[3] != 0;
        for (uint32_t i = 0; i < 9; i++) sh[i] = v4_ld<M>(at + i * 16);
        for (uint32_t i = 0; i < 3; i++) dir[i] = d3_rf<M>(to + i * 4);
        for (uint32_t i = 0; i < 4; i++) colour[i] = d3_rf<M>(to + 16 + i * 4);
    }
    if (!taken) {
        for (uint32_t i = 0; i < 12; i += 4) d3_wf<M>(to + i, zero);
        const V4 black = ldu<M>(0x01A0C2F8);
        stu<M>(to + 16, black);
        stu<M>(to + 32, black);
        return;
    }
    V4 ambient[3];
    float rest[4];
    sh_ambient<M>(ctx, ambient);
    sh_colour<M>(sh, ambient, rest);
    for (uint32_t i = 0; i < 3; i++) d3_wf<M>(to + i * 4, dir[i]);
    for (uint32_t i = 0; i < 4; i++) d3_wf<M>(to + 16 + i * 4, colour[i]);
    for (uint32_t i = 0; i < 4; i++) d3_wf<M>(to + 32 + i * 4, rest[i] + colour[i]);
}

/* Every set bit of a TSparseArray, as a TConstSetBitIterator finds them; the elements are 4 bytes. */
template <class M, class F> inline void each_set(uint32_t array, F f)
{
    auto bits = [&]() {
        const uint32_t other = M::r32(array + 0x1C);
        return other ? other : array + 0xC;
    };
    uint32_t words = bits(), word = M::r32(words), at = 0, left = ~0u;
    for (;;) {
        while (!word) {
            at++;
            if (((int32_t)M::r32(array + 0x20) - 1) / 32 < (int32_t)at) return;
            word = M::r32(words + at * 4);
            left = ~0u;
        }
        const int32_t index = (int32_t)(at * 32 + (uint32_t)__builtin_ctz(word));
        if (index >= (int32_t)M::r32(array + 0x20)) return;
        f(M::r32(M::r32(array) + (uint32_t)index * 4));
        left &= ~(1u << (index & 31));
        words = bits();
        word = M::r32(words + at * 4) & left;
    }
}


/* 001BC248: the light of the static lights, made again from the lights that are near (001B9508 looks at one). depth as above. */
template <class M> inline void static_lights(ppu_context* ctx, uint32_t state, uint32_t depth)
{
    const uint32_t comp = M::r32(state), only = M::r32(0x01A103F4);
    const bool told = only == 0 || only == comp;
    const uint64_t sp = ctx->gpr[1];
    if (M::r32(0x01A103C4) && told) {                                /* a debugging list to clear first */
        ctx->gpr[1] = sp - depth;
        ctx->gpr[3] = state;
        D3_CALL(M, ctx, 001BC248);
        ctx->gpr[1] = sp;
        return;
    }
    const uint32_t frame = (uint32_t)sp - depth - 0x1E0;
    M::fill(state + 0x1D0, 0, 0x120);
    ctx->gpr[1] = sp - depth - 0x1E0;
    bool some = false;
    if (!(M::r32(0x01A103E4) && told) && !M::r32(comp + 0x110))
        each_set<M>(M::r32(0x0199B880) + 0x1E0, [&](uint32_t l) {
            if (!some) M::fill(frame + 208, 0, 144);
            some = true;
            ctx->gpr[3] = state;
            ctx->gpr[4] = l;
            ctx->gpr[5] = state + 464;
            ctx->gpr[6] = state + 608;
            ctx->gpr[7] = frame + 208;
            ctx->gpr[8] = state + 4;
            ctx->gpr[9] = 1;
            D3_CALL(M, ctx, 001B9508);
        });
    V4 sh[9] = {};                                                   /* without any light it is 0, and has no direction */
    if (some) for (uint32_t i = 0; i < 9; i++) sh[i] = v4_ld<M>(frame + 208 + i * 16);
    take_shadow_light<M>(ctx, sh, frame + 208, state + 752, some ? d3_rf<M>(0x0008C3F0) : 0.0f, 0.0f);
    ctx->gpr[1] = sp;
}

inline int32_t to_int(float f)
{
    return f >= 2147483648.0f ? 0x7FFFFFFF : f >= -2147483648.0f ? (int32_t)f : INT32_MIN;      /* fctiwz; a NaN gives the least */
}
/* the engine's SRand: 0 to 1 */
template <class M> inline float srand_fraction()
{
    const uint32_t s = M::r32(0x019BD6A0) * 0x0BB38435u + 0x3619636Bu;
    M::w32(0x019BD6A0, s);
    const uint32_t u = (s & 0x007FFFFF) | 0x3F800000;
    float f;
    memcpy(&f, &u, 4);
    return f - (float)(int64_t)f;
}

/* 001BDE40: what the light is to become: from the light maps' volumes, the lights that move and the world's own. False, with
 * nothing written, when a rare way is to be gone: call the original then. light: the dominant light. */
template <class M> inline bool environment(ppu_context* ctx, uint32_t state, uint32_t light)
{
    const uint32_t comp = M::r32(state), flags = M::r32(comp + 0xC0);
    if (M::r32(0x01A103D0) || M::r32(0x01A103E4) || M::r32(0x01A103C4) || M::r32(0x01A103E0)) return false;  /* debugging */
    const bool own = M::r32(comp + 0x110) != 0;                          /* lights of its own only */
    const uint32_t world = M::r32(0x0199B880);
    const float one = d3_rf<M>(0x001BDE00), zero = d3_rf<M>(0x001BDE04);
    const uint64_t sp = ctx->gpr[1];
    const uint32_t frame = (uint32_t)sp - 0x1730, all = frame + 2496;

    /* the volumes of the levels: nothing but the stack is written there */
    V4 baked[9] = {};
    if (!own) {
        if (M::r32(0x01A103C8)) return false;
        const uint32_t part = frame + 2784, weight_at = frame + 5236;
        float total = zero;
        ctx->gpr[1] = sp - 0x1730;
        for (int32_t i = 0; i < (int32_t)M::r32(world + 0x48); i++) {
            const uint32_t volume = M::r32(M::r32(M::r32(world + 0x44) + (uint32_t)i * 4) + 0x2CC);
            if (!volume || !M::r32(volume)) continue;
            M::fill(part, 0, 144);
            M::w32(weight_at, 0);
            ctx->gpr[3] = volume;
            ctx->gpr[4] = M::r64(state + 4);
            ctx->gpr[5] = (uint64_t)M::r32(state + 0xC) << 32;
            ctx->gpr[6] = flags >> 20 & 1;
            ctx->gpr[7] = 0;
            ctx->gpr[8] = state + 1492;
            ctx->gpr[9] = weight_at;
            ctx->gpr[10] = part;
            D3_CALL(M, ctx, 001BD470);
            for (uint32_t k = 0; k < 9; k++) baked[k] = baked[k] + v4_ld<M>(part + k * 16);
            total = total + d3_rf<M>(weight_at);
        }
        ctx->gpr[1] = sp;
        if (total <= zero) return false;                                 /* no volume here: the sky's light instead */
        const V4 k = v4_splat(one / total);
        for (int i = 0; i < 9; i++) baked[i] = baked[i] * k;
    }

    ctx->gpr[1] = sp - 0x1730;
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 001B4968);
    M::fill(state + 800, 0, 288);
    d3_wf<M>(state + 0x44C, one);
    M::fill(all, 0, 144);
    auto add_light = [&](uint32_t l) {
        ctx->gpr[3] = state;
        ctx->gpr[4] = l;
        ctx->gpr[5] = state + 800;
        ctx->gpr[6] = state + 944;
        ctx->gpr[7] = all;
        ctx->gpr[8] = state + 4;
        ctx->gpr[9] = 0;
        D3_CALL(M, ctx, 001B9508);
    };
    if (!own) {
        ctx->gpr[3] = state + 1564;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 00F107CC);
        if (M::r32(0x01A103D4) == 0) {
            ctx->gpr[3] = state + 1576;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 00F107CC);
        }
        each_set<M>(world + 432, add_light);
        if (flags & 0x20000000) {
            if (const uint32_t l = M::r32(world + 0x240)) add_light(l);
            each_set<M>(world + 628, add_light);
            each_set<M>(world + 580, add_light);
        } else if (flags & 0x08000000) {
            bool lit = false;
            if (light && !(d3_rf<M>(state + 0x68) > d3_rf<M>(comp + 0xDC))) {
                ctx->gpr[3] = state;
                ctx->gpr[4] = light;
                ctx->gpr[5] = state + 32;
                ctx->gpr[6] = 0;
                ctx->gpr[7] = frame + 5232;
                D3_CALL(M, ctx, 001B8348);
                lit = (uint32_t)ctx->gpr[3] != 0;
            }
            if (!lit) d3_wf<M>(state + 0x44C, zero);
        }
        ctx->gpr[3] = state + 1492;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 00F3940C);
    }
    V4 to[9], sum[9], ambient[3];
    for (int32_t i = 0; i < (int32_t)M::r32(comp + 0x110); i++) add_light(M::r32(M::r32(comp + 0x10C) + (uint32_t)i * 4));
    sh_ambient<M>(ctx, ambient);
    for (uint32_t i = 0; i < 9; i++) to[i] = v4_ld<M>(state + 800 + i * 16), sum[i] = v4_ld<M>(all + i * 16);
    if (!own) {
        for (int i = 0; i < 9; i++) to[i] = to[i] + baked[i];
        if (M::r32(0x01A103E8)) for (int i = 0; i < 9; i++) sum[i] = sum[i] + baked[i];
        else {                                                           /* only its mean */
            const float mean = d3_rf<M>(0x01A0C5C0);
            for (int c = 0; c < 3; c++) {
                const V4 k = v4_splat(baked[c * 3][0] * mean);
                for (int i = 0; i < 3; i++) sum[c * 3 + i] = sum[c * 3 + i] + ambient[i] * k;
            }
        }
    }
    /* the component's own ambient light, and its light from one direction */
    const float faint = d3_rf<M>(0x001BDE34);
    for (uint32_t c = 0; c < 3; c++) {
        const V4 k = v4_splat(d3_rf<M>(comp + 0xA8 + c * 4) * faint);
        for (uint32_t i = 0; i < 3; i++) v4_st<M>(state + 800 + (c * 3 + i) * 16, v4_fix(to[c * 3 + i] + ambient[i] * k));
    }
    d3v::V3 from = {d3_rf<M>(comp + 0x9C), d3_rf<M>(comp + 0xA0), d3_rf<M>(comp + 0xA4)};
    d3v::safe_normal(one, d3_rf<M>(0x001BDE3C), zero, d3_rf<M>(0x001BDE38), from);
    V4 basis[3];
    d3_sh_basis<M>(ctx, from.x, from.y, from.z, basis);
    for (uint32_t c = 0; c < 3; c++) {
        const V4 k = v4_splat(d3_rf<M>(comp + 0x8C + c * 4));
        for (uint32_t i = 0; i < 3; i++) sum[c * 3 + i] = sum[c * 3 + i] + basis[i] * k;
    }
    take_shadow_light<M>(ctx, sum, all, state + 0x440, one, zero);
    ctx->gpr[1] = sp;
    return true;
}

/* 001C3070, Tick. Its frame is 0x130 bytes. */
template <class M> inline void tick(ppu_context* ctx, uint32_t state, float dt)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t frame = (uint32_t)sp - 0x130;
    const float ox = d3_rf<M>(state + 0x20), oy = d3_rf<M>(state + 0x24), oz = d3_rf<M>(state + 0x28), oradius = d3_rf<M>(state + 0x1C);
    const uint32_t bits = M::r32(state + 0x5C4);
    uint32_t comp = M::r32(state);
    bool whole = bits >> 31;
    if (bits & 0x40000000) {
        const uint64_t frames = M::r64(0x019BD720);
        const uint64_t tenth = (uint64_t)((unsigned __int128)M::r64(0x0159FA20) * frames >> 64) >> 3;
        const uint64_t digit = frames - tenth * 10;
        ctx->gpr[1] = sp - 0x130;
        D3_CALL(M, ctx, 00E99C54);
        ctx->gpr[1] = sp;
        const float chance = (float)(int32_t)ctx->gpr[3] * d3_rf<M>(0x001C3038) * d3_rf<M>(0x001C303C);
        if ((int64_t)digit == (int64_t)to_int(chance)) whole = true;
    }
    auto owner = [&]() -> uint32_t {
        uint32_t shown;
        if (update_owner<M>(ctx, state, 0x130, &shown)) return shown;
        ctx->gpr[1] = sp - 0x130;
        ctx->gpr[3] = state;
        t_rare = true;
        D3_CALL(M, ctx, 001C2088);
        t_rare = false;
        ctx->gpr[1] = sp;
        return (uint32_t)ctx->gpr[3];
    };
    auto find_dominant = [&](uint32_t to, uint32_t* light, float* factor) {          /* 001C1820 */
        ctx->gpr[1] = sp - 0x130;
        ctx->gpr[3] = state;
        ctx->gpr[4] = frame + to;
        ctx->gpr[5] = frame + to + 4;
        D3_CALL(M, ctx, 001C1820);
        ctx->gpr[1] = sp;
        *light = M::r32(frame + to);
        *factor = d3_rf<M>(frame + to + 4);
    };
    auto renew = [&](uint32_t light) {
        ctx->gpr[1] = sp - 0x130;
        if (environment<M>(ctx, state, light)) {
            ctx->gpr[1] = sp;
            return;
        }
        ctx->gpr[3] = state;
        ctx->gpr[4] = light;
        t_rare = true;
        D3_CALL(M, ctx, 001BDE40);
        t_rare = false;
        ctx->gpr[1] = sp;
    };
    auto lights = [&](uint32_t light, float factor) {
        if (hand_over<M>(ctx, state, light, factor, 0, 0x130)) return;
        ctx->gpr[1] = sp - 0x130;
        ctx->gpr[3] = state;
        ctx->gpr[4] = light;
        ctx->gpr[6] = 0;
        ctx->fpr[1] = factor;
        t_rare = true;
        D3_CALL(M, ctx, 001B6448);
        t_rare = false;
        ctx->gpr[1] = sp;
    };
    uint32_t light;
    float factor;
    if (whole || M::r32(comp + 0xC0) & 0x00400000) {                                 /* everything, with no change over time */
        owner();
        find_dominant(0x80, &light, &factor);
        renew(light);
        static_lights<M>(ctx, state, 0x130);
        M::move(state + 0x80, state + 0x320, 0x120);
        M::move(state + 0x1A0, state + 0x440, 0x30);
        lights(light, factor);
        M::w32(state + 0x5C4, M::r32(state + 0x5C4) & 0x3FFFFFFF);
        return;
    }
    float drawn = d3_rf<M>(0x001C3040);
    for (int32_t i = 0; i < (int32_t)M::r32(comp + 0x68); i++) {
        const uint32_t c = M::r32(M::r32(comp + 0x64) + (uint32_t)i * 4);
        if (!c) continue;
        const float t = d3_rf<M>(c + 0x1D0);
        if (!(t <= drawn)) drawn = t;
    }
    const float one = d3_rf<M>(0x001C3044);
    const bool seen = !(world_time<M>() - drawn >= one);
    factor = d3_rf<M>(state + 0x68);
    const float ax = d3_rf<M>(state + 4), ay = d3_rf<M>(state + 8), az = d3_rf<M>(state + 0xC);
    light = M::r32(comp + 0x60);
    bool close = false;
    if (M::r32(comp + 0xC0) & 0x02000000) {
        if (!owner()) return;
        auto moved = [&]() {
            return d3_rf<M>(state + 0x20) != ox || d3_rf<M>(state + 0x24) != oy || d3_rf<M>(state + 0x28) != oz ||
                   d3_rf<M>(state + 0x1C) != oradius;
        };
        if (moved()) find_dominant(0x70, &light, &factor);
        float size = d3_rf<M>(state + 0x1C);
        float d2 = d3_rf<M>(0x001C3048);
        if (M::r32(0x019BD6DC)) {
            d2 = d3_rf<M>(0x001C304C);
            const uint32_t engine = M::r32(0x01999164);
            for (int32_t i = 0; i < (int32_t)M::r32(engine + 0x4B8); i++) {          /* the players' views */
                const uint32_t p = M::r32(M::r32(engine + 0x4B4) + (uint32_t)i * 4);
                if (!p) continue;
                const float y = d3_rf<M>(p + 0xA4) - d3_rf<M>(state + 8), x = d3_rf<M>(p + 0xA0) - d3_rf<M>(state + 4),
                            z = d3_rf<M>(p + 0xA8) - d3_rf<M>(state + 0xC);
                const float m = d3v::fma1(z, z, d3v::fma1(x, x, y * y));
                d2 = d3v::pick(d2 - m, m, d2);
            }
        }
        const float tiny = d3_rf<M>(0x001C3054), most = d3_rf<M>(0x001C3058);
        auto clamp = [&](float v) {                                                  /* the differences are doubles here */
            const double lo = (double)v - (double)one;
            const float u = (double)v - (double)most >= 0.0 ? most : v;
            return lo >= 0.0 ? u : one;
        };
        size = size * d3_rf<M>(0x001C3050);
        size = d3v::pick(tiny - size, tiny, size);
        const float slow = clamp(__builtin_sqrtf(d2) / size);
        comp = M::r32(state);
        const float since = world_time<M>() - d3_rf<M>(state + 0x50);
        const float every = seen ? d3_rf<M>(state + 0x58) : d3_rf<M>(state + 0x54);
        const float dy = ay - d3_rf<M>(state + 8), dx = ax - d3_rf<M>(state + 4), dz = az - d3_rf<M>(state + 0xC);
        const float way = __builtin_sqrtf(d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy))) * d3_rf<M>(comp + 0x7C);
        const float over = (slow * every) / clamp(way / d3v::pick(dt - tiny, dt, tiny));
        if (!(over >= since)) {
            d3_wf<M>(state + 0x50, world_time<M>());
            for (uint32_t i = 0; i < 12; i += 4) M::w32(state + 0x5C + i, M::r32(state + 0x20 + i));
            if (moved()) renew(light);
            double k2, k3;
            uint64_t u = M::r64(0x001C3060);
            memcpy(&k2, &u, 8);
            u = M::r64(0x001C3068);
            memcpy(&k3, &u, 8);
            d3_wf<M>(state + 0x54, (float)((double)d3_rf<M>(M::r32(state) + 0x74) * fma((double)srand_fraction<M>(), k2, k3)));
            d3_wf<M>(state + 0x58, (float)((double)d3_rf<M>(M::r32(state) + 0x78) * fma((double)srand_fraction<M>(), k2, k3)));
        }
        interpolate<M>(state, dt, over);
        close = !(d2 >= size * size);
    }
    if (!seen && !close) return;
    static_lights<M>(ctx, state, 0x130);
    lights(light, factor);
}
}  // namespace d3le
