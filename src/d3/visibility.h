/*
 * The render thread's search for what each view sees (UE3's FSceneRenderer::InitViews): the walk through the scene's
 * octree (0061DC70), one primitive and its LOD children (0061DB80, 0061D540), and what is noted of a primitive that is
 * seen (0061BD78). The four are one piece of C++ here; the guest calls that stay are the virtual ones, the occlusion
 * query (012A82E8) and the rare small ones.
 *
 * Names (worked out from the code):
 *   the renderer   +0 scene, +8 its collector, +30 time now, +34 time of the frame, +38 and +EC for the occlusion
 *                  query, +58 views (4256 bytes each), +5C their number, +D0 the largest draw distance squared, +D4
 *   a view         +0 family, +4 view state, +370 origin, +380 frustum (planes for four at once from +400, or where
 *                  +480 says; their number at +490), +4F0 LOD distance factor, +560 the relevance words
 *   a compact info (84 bytes) +0 scene info, +4 proxy, +8 component, +10 origin, +1C extent, +28 radius, +2C least and
 *                  +30 largest draw distance squared, +3C the distance squared below which its children are drawn
 *                  instead, +44 flags, +48 children, +4C their number
 */
#pragma once
#include "d3/gcm.h"
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace vis {
using d3v::fma1;

enum : uint32_t {
    kViewSize = 4256,
    kDistanceScale = 0x01A12D90,
    kFades = 0x01A17798,        /* is anything faded in and out at its draw distance? (0 in the game) */
    kMemStack = 0x01A12A34,     /* the render thread's memory stack: top, end */
    kAbs = 0x0017E170,          /* 80000000 */
    kMinusZero = 0x01A57100,
};

/* A constant of the executable: the check changes those too, so it reads them. */
template <class M> inline float k(uint32_t ea, float v) { return M::overlay ? d3_rf<M>(ea) : v; }
/* What f1 holds when the original is done: the tree walk stores it into some of its nodes, where nothing reads it. */
template <class M> inline void left_f1(ppu_context* ctx, float v) { ctx->fpr[1] = v; }
template <class M> inline void prefetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(M::at(ea));
}
template <class M> inline V4 ld4(uint32_t ea)
{
    V4b b;
    M::rd(ea, &b, 16);
    return (V4)v4_swap(b);
}
/* A bit array: 16 bytes of its own, or the address at +10 */
template <class M> inline void set_bit(uint32_t array, int32_t index)
{
    const uint32_t far_away = M::r32(array + 0x10);
    const uint32_t w = (far_away ? far_away : array) + (uint32_t)(index / 32) * 4;
    M::w32(w, M::r32(w) | 1u << (index & 31));
}
/* a virtual call; the arguments are in place */
template <class M> inline void vcall(ppu_context* ctx, uint32_t object, uint32_t slot)
{
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(object) + slot)));
}
/* The engine's hash of a pointer. */
inline uint32_t pointer_hash(uint32_t p)
{
    uint32_t a = 0x9E3779B9u - p, c = 0u - p, b = p;
    a ^= p << 8;
    c -= a, b -= a;
    c ^= a >> 13;
    b -= c, a -= c;
    b ^= c >> 12;
    a -= b, c -= b;
    a ^= b << 16;
    c -= a, b -= a;
    c ^= a >> 5;
    b -= c, a -= c;
    b ^= c >> 3;
    a -= b, c -= b;
    a ^= b << 10;
    c -= a;
    return c ^ a >> 15;
}

/* ---- the frustum ---------------------------------------------------------- */
/* A view's planes, four at once, in host order. They do not change while the tree is walked, and are read group by
 * group, when first needed. */
struct Planes {
    enum { kMost = 8 };
    uint32_t ea;
    int32_t count, loaded;
    V4 p[kMost][4];
};
template <class M> inline void planes_start(Planes& f, uint32_t view)
{
    const uint32_t far_away = M::r32(view + 0x480);
    f.ea = far_away ? far_away : view + 0x400;
    f.count = (int32_t)M::r32(view + 0x490);
    f.loaded = 0;
}
template <class M> inline const V4* planes_group(Planes& f, int32_t g, V4* spare)
{
    if (g < f.loaded) return f.p[g];
    const uint32_t ea = f.ea + (uint32_t)g * 64;
    V4* to = g < Planes::kMost ? f.p[g] : spare;
    for (int i = 0; i < 4; i++) to[i] = v4_ld<M>(ea + i * 16);
    if (g < Planes::kMost) f.loaded = g + 1;
    return to;
}
template <class M> inline V4u sign_mask() { return (V4u){} + (M::overlay ? M::r32(kAbs) : 0x80000000u); }
template <class M> inline V4 mul(V4 a, V4 b) { return M::overlay ? v4_madd(a, b, v4_ld<M>(kMinusZero)) : a * b; }
template <class M> inline V4 distance(const V4* p, V4 x, V4 y, V4 z)
{
    return v4_madd(z, p[2], v4_madd(y, p[1], mul<M>(x, p[0]))) - p[3];
}
template <class M> inline V4 push_out(const V4* p, V4 ex, V4 ey, V4 ez, V4u sign)
{
    return v4_madd(ez, v4_andc(p[2], sign), v4_madd(ey, v4_andc(p[1], sign), mul<M>(ex, v4_andc(p[0], sign))));
}

/* 00180760 and 0017E178: the sphere and then, unless all of that is inside, the box about the same centre. */
template <class M> inline bool sphere_and_box(Planes& f, V4 o, V4 e, float radius)
{
    const V4u sign = sign_mask<M>();
    const V4 x = V4_SPLAT(o, 0), y = V4_SPLAT(o, 1), z = V4_SPLAT(o, 2);
    const V4 r = v4_splat(radius), minus = (V4)((V4u)r ^ sign);
    V4 spare[4], d[Planes::kMost];
    bool inside = true;
    for (int32_t i = 0, g = 0; i < f.count; i += 4, g++) {
        const V4 t = distance<M>(planes_group<M>(f, g, spare), x, y, z);
        if (g < Planes::kMost) d[g] = t;
        if (v4_bits((V4u)(t > r))) return false;
        if (v4_bits((V4u)(t > minus))) inside = false;
    }
    if (inside) return true;
    const V4 ae = v4_andc(e, sign);
    const V4 ex = V4_SPLAT(ae, 0), ey = V4_SPLAT(ae, 1), ez = V4_SPLAT(ae, 2);
    for (int32_t i = 0, g = 0; i < f.count; i += 4, g++) {
        const V4* p = planes_group<M>(f, g, spare);
        const V4 t = g < Planes::kMost ? d[g] : distance<M>(p, x, y, z);
        if (v4_bits((V4u)(t > push_out<M>(p, ex, ey, ez, sign)))) return false;
    }
    return true;
}
/* 0017E178 alone */
template <class M> inline bool box(Planes& f, V4 o, V4 e)
{
    const V4u sign = sign_mask<M>();
    const V4 x = V4_SPLAT(o, 0), y = V4_SPLAT(o, 1), z = V4_SPLAT(o, 2);
    const V4 ae = v4_andc(e, sign);
    const V4 ex = V4_SPLAT(ae, 0), ey = V4_SPLAT(ae, 1), ez = V4_SPLAT(ae, 2);
    V4 spare[4];
    for (int32_t i = 0, g = 0; i < f.count; i += 4, g++) {
        const V4* p = planes_group<M>(f, g, spare);
        if (v4_bits((V4u)(distance<M>(p, x, y, z) > push_out<M>(p, ex, ey, ez, sign)))) return false;
    }
    return true;
}
/* 00180558: is a cube outside (0), cut (1) or inside (2)? */
template <class M> inline int cube(Planes& f, V4 o, float size)
{
    const V4u sign = sign_mask<M>();
    const V4 x = V4_SPLAT(o, 0), y = V4_SPLAT(o, 1), z = V4_SPLAT(o, 2);
    const V4 e = v4_andc(v4_splat(size), sign);
    V4 spare[4];
    int at = 2;
    for (int32_t i = 0, g = 0; i < f.count; i += 4, g++) {
        const V4* p = planes_group<M>(f, g, spare);
        const V4 t = distance<M>(p, x, y, z), out = push_out<M>(p, e, e, e, sign);
        if (v4_bits((V4u)(t > out))) return 0;
        if (v4_bits((V4u)(t > (V4)((V4u)out ^ sign)))) at = 1;
    }
    return at;
}

/* ---- a primitive that is seen: 0061BD78 ------------------------------------ */
/* 012A747C: an array in the memory stack gets one more word. `slot`: where the original's frame holds the word. */
template <class M> inline void push(ppu_context* ctx, uint64_t sp, uint32_t array, uint32_t word, uint32_t slot)
{
    const uint32_t n = M::r32(array + 4);
    if ((int32_t)(n + 1) > (int32_t)M::r32(array + 8)) {
        M::w32((uint32_t)sp + slot, word);
        ctx->gpr[3] = array;
        ctx->gpr[4] = sp + slot;
        D3_CALL(M, ctx, 012A747C);
        return;
    }
    M::w32(array + 4, n + 1);
    const uint32_t at = M::r32(array) + n * 4;
    if (at) M::w32(at, word);
}
/* 00222D50: the same for an ordinary array */
template <class M> inline void add(ppu_context* ctx, uint32_t array, uint32_t word)
{
    const uint32_t n = M::r32(array + 4);
    if ((int32_t)(n + 1) > (int32_t)M::r32(array + 8)) {
        ctx->gpr[3] = array;
        ctx->gpr[4] = word;
        D3_CALL(M, ctx, 00222D50);
        return;
    }
    const uint32_t data = M::r32(array);
    M::w32(array + 4, n + 1);
    const uint32_t at = data + n * 4;
    if (at) M::w32(at, word);
}
/* 012A75C0: is it drawn in this depth group? */
inline uint32_t in_group(uint32_t relevance, uint32_t g) { return relevance >> (25 - g) & 1; }

struct Seen {
    bool relevant;      /* what 0061BD78 returns */
    bool marked;        /* does this view's bit go into the word of the views that see it? */
};

/* The light interactions of a primitive: which are drawn in which of the view's lists. */
template <class M> inline void lights(ppu_context* ctx, uint64_t sp, uint32_t view, uint32_t info, uint32_t rel, uint32_t lit_decals)
{
    for (uint32_t at = M::r32(info + 0x94); at;) {
        const uint32_t light = M::r32(at + 0xC);
        prefetch<M>(M::r32(at + 0x34));
        const uint32_t type = M::r8(light + 0x158);
        const uint32_t flags = M::r32(at + 0x14), relevance = M::r32(rel);
        const bool draws = (!(flags >> 30 & 1) && type != 0) || ((relevance >> 10 & 1) && (type == 2 || type == 3));
        const uint32_t main_light = M::r32(info + 0xB8);
        const uint32_t main_type = main_light ? M::r8(main_light + 0x158) : 0;
        const bool baked = type == 3 || type == 5 || type == 7;
        bool done = baked;                      /* drawn with the base pass already */
        if (!done && M::r32(light + 0x148)) {
            if (main_light && main_light == light && type == 2) done = true;
            else if (main_light && main_type == 2 && type == 1) {
                if (M::r32(info + 0x34) >> 12 & 1) done = true;
                else if (M::r32(info + 0xBC) && in_group(relevance, 2)) done = M::r32(0x01A13138) == 0;
            }
        }
        if (!done && main_light && (main_type == 3 || main_type == 5 || main_type == 7)) {
            const uint32_t other = M::r32(info + 0xBC);
            done = other && other == light && type == 1;
        }
        M::w32(at + 0x14, (flags & ~0x08000000u) | (draws && !done ? 0x08000000u : 0));
        const uint32_t next = M::r32(at + 0x34);
        if (draws) {
            const uint32_t list = M::r32(view + 0x7E4) + M::r32(at + 8) * 156;
            for (uint32_t g = 0; g < 4; g++) {
                if (!in_group(M::r32(rel), g)) continue;
                const uint32_t to = list + g * 28;
                M::w32(to + 28, 1);
                if (done) continue;
                if (M::r32(rel) >> 30 & 1) push<M>(ctx, sp, to + 4, info, 0x78);
                if (lit_decals) push<M>(ctx, sp, to + 16, info, 0x78);
            }
        }
        at = next;
    }
}

/* The static meshes of a primitive that are near enough, and not too near, at this distance. */
template <class M> inline void static_meshes(ppu_context* ctx, uint32_t R, uint32_t view, uint32_t c, uint32_t info, float d2, float radius,
                                             uint32_t flags, bool fades, uint32_t one_id)
{
    const uint32_t scene = M::r32(R);
    const float thr = (int32_t)M::r32(scene + 0x4E34) > 0 || (int32_t)M::r32(scene + 0x4E38) > 0 ? d3_rf<M>(0x01A21C48) : d3_rf<M>(0x01A21C44);
    const float lod = d3_rf<M>(view + 0x4F0);
    const float r2 = radius * radius, d = d2 * (lod * lod);
    const float v = d3_rf<M>(0x01A21C4C) * d, t = d * thr;
    const bool velocity = !(r2 <= v), depth = !(r2 <= t);
    const bool third = !(flags >> 27 & 1) && !(r2 <= d * d3_rf<M>(0x01A24D08));
    if (flags >> 19 & 1) {
        const int32_t id = (int32_t)one_id;
        set_bit<M>(view + 0x56C, id);
        const uint32_t f = M::r32(c + 0x44);
        if ((f >> 18 & 1) && velocity) set_bit<M>(view + 0x5C0, id);
        M::w32(view + 0x103C, M::r32(view + 0x103C) + 1);
        if ((f >> 17 & 1) && depth) set_bit<M>(view + 0x588, id);
        if (third) set_bit<M>(view + 0x5A4, id);
        return;
    }
    const int32_t n = (int32_t)M::r32(info + 0x14);
    if (n <= 0) return;
    const uint32_t list = M::r32(info + 0x10);
    const float g = d3_rf<M>(kDistanceScale), g2 = g * g;
    const auto in_range = [&](uint32_t mesh, uint32_t b) {
        const float least = d3_rf<M>(mesh + 0x104) * (b ? g2 : k<M>(0x0061BD6C, 1.0f)), most = d3_rf<M>(mesh + 0x108) * g2;
        return !(least > d) && most > d;
    };
    int32_t pick = -1, first = 0;
    for (; first < n; first++) {
        const uint32_t mesh = M::r32(list + (uint32_t)first * 4), b = M::r8(mesh + 0xFC);
        if (!in_range(mesh, b)) continue;
        pick = (int8_t)b;
        if (fades && pick != -1) {
            ctx->gpr[3] = R;
            ctx->gpr[4] = view;
            ctx->gpr[5] = (uint64_t)(int64_t)pick;
            ctx->gpr[6] = c;
            D3_CALL(M, ctx, 0061B9A8);
            pick = (int32_t)ctx->gpr[3];
        }
        break;
    }
    uint32_t drawn = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t mesh = M::r32(list + (uint32_t)i * 4), b = M::r8(mesh + 0xFC);
        if (pick != -1 ? (int8_t)b != pick : !in_range(mesh, b)) continue;
        const int32_t id = (int32_t)M::r32(mesh + 0x114);
        const uint32_t f = M::r32(mesh + 0xD8);
        drawn++;
        set_bit<M>(view + 0x56C, id);
        if (velocity && (f >> 28 & 1)) set_bit<M>(view + 0x5C0, id);
        if (depth && (f >> 17 & 1)) set_bit<M>(view + 0x588, id);
        if (third) set_bit<M>(view + 0x5A4, id);
    }
    if (drawn) M::w32(view + 0x103C, M::r32(view + 0x103C) + drawn);
}

/* The decals on a primitive that are drawn as static meshes. */
template <class M> inline void static_decals(ppu_context* ctx, uint32_t view, uint32_t proxy, float d2)
{
    Planes f;
    bool have = false;
    const float half = k<M>(0x0061BD70, 0.5f);
    for (int32_t i = 0; i < (int32_t)M::r32(proxy + 0x58); i++) {
        const uint32_t decal = M::r32(M::r32(proxy + 0x54) + (uint32_t)i * 4);
        if (!decal) continue;
        const uint32_t mesh = M::r32(decal + 0x1C0);
        const auto scale = [] {
            const float g = d3_rf<M>(kDistanceScale);
            return g * g;
        };
        const float least = d3_rf<M>(mesh + 0x104) * (M::r8(mesh + 0xFC) ? scale() : k<M>(0x0061BD6C, 1.0f));
        left_f1<M>(ctx, least);
        if (d2 < least) continue;
        const float most = d3_rf<M>(mesh + 0x108) * scale();
        left_f1<M>(ctx, most);
        if (d2 >= most) continue;
        const float none = k<M>(0x0061BD68, 0.0f);
        const float w = d3_rf<M>(view + 0x37C);
        float dist = none;
        if (!(w <= none)) {
            const float x = (d3_rf<M>(decal + 0xD0) + d3_rf<M>(decal + 0xDC));
            const float y = (d3_rf<M>(decal + 0xD4) + d3_rf<M>(decal + 0xE0));
            const float z = (d3_rf<M>(decal + 0xD8) + d3_rf<M>(decal + 0xE4));
            const float dy = fma1(y, half, -d3_rf<M>(view + 0x374));
            const float dx = fma1(x, half, -d3_rf<M>(view + 0x370));
            const float dz = fma1(z, half, -d3_rf<M>(view + 0x378));
            dist = fma1(dz, dz, fma1(dx, dx, dy * dy));
        }
        const float limit = d3_rf<M>(decal + 0xEC);
        left_f1<M>(ctx, limit);
        if (limit != none && !(limit > dist)) continue;
        const V4 lo = v4_ldsplat<M>(decal + 0xD0), hi = v4_ldsplat<M>(decal + 0xDC);
        const V4 a = { lo[0], d3_rf<M>(decal + 0xD4), d3_rf<M>(decal + 0xD8), 0 };
        const V4 b = { hi[0], d3_rf<M>(decal + 0xE0), d3_rf<M>(decal + 0xE4), 0 };
        const V4 h = v4_splat(half), e = (b - a) * h;
        left_f1<M>(ctx, e[0]);
        if (!have) planes_start<M>(f, view), have = true;
        if (!box<M>(f, (a + b) * h, e)) continue;
        set_bit<M>(view + 0x5DC, (int32_t)M::r32(mesh + 0x114));
    }
}

/* sp: r1 in 0061BD78's frame (0x180 bytes). c: the compact info; index: which view. */
template <class M> inline Seen seen(ppu_context* ctx, uint64_t sp, uint32_t R, uint32_t index, uint32_t view, uint32_t c, float d2, uint32_t unoccluded)
{
    ctx->gpr[1] = sp;
    const uint32_t info = M::r32(c), proxy = M::r32(c + 4), state = M::r32(view + 4);
    if constexpr (!M::overlay) {
        const uint32_t meshes = M::r32(info + 0x10);
        if ((int32_t)M::r32(info + 0x14) > 0 && !(M::r32(c + 0x44) >> 19 & 1)) {
            const uint32_t mesh = M::r32(meshes);
            prefetch<M>(mesh + 0xD8);
            prefetch<M>(mesh + 0x114);
        }
        if (const uint32_t first = M::r32(info + 0x94)) prefetch<M>(first + 0x8), prefetch<M>(first + 0x34);
        if (const uint32_t owner = M::r32(info + 0xC)) prefetch<M>(owner + 0xE0);
    }
    const uint32_t id = M::r32(info + 0x1C), one_id = M::r32(info + 0x30);
    const uint32_t rel = M::r32(view + 0x560) + (id << 2);
    left_f1<M>(ctx, d2);
    uint32_t r;
    const uint32_t relevance = M::r32(M::r32(M::r32(proxy) + 0x2C));        /* GetViewRelevance */
    if (relevance == 0x01182F28) r = M::r32(proxy + 0xAC);
    else {
        ctx->gpr[3] = sp + 0x70;
        ctx->gpr[4] = proxy;
        ctx->gpr[5] = view;
        if (relevance == 0x006A9894) D3_CALL(M, ctx, 006A9894);
        else d3_icall<M>(ctx, relevance);
        r = M::r32((uint32_t)sp + 0x70);
    }
    r |= 0x20;
    M::w32(rel, r);

    const float radius = d3_rf<M>(c + 0x28);
    const uint32_t flags = M::r32(c + 0x44);
    bool fades = false;
    if (M::r32(kFades) && state) {
        const float none = k<M>(0x0061BD68, 0.0f);
        left_f1<M>(ctx, none);
        fades = !(d3_rf<M>(view + 0x37C) <= none);
    }
    if (r >> 31) static_meshes<M>(ctx, R, view, c, info, d2, radius, flags, fades, one_id);
    else if (fades && !(r >> 29 & 1)) {
        ctx->gpr[3] = proxy;
        ctx->gpr[4] = view;
        vcall<M>(ctx, proxy, 0x28);
        ctx->gpr[5] = (uint64_t)(int64_t)(int8_t)ctx->gpr[3];
        ctx->gpr[3] = R;
        ctx->gpr[4] = view;
        ctx->gpr[6] = c;
        D3_CALL(M, ctx, 0061B9A8);
    }
    r = M::r32(rel);
    if (r >> 30 & 1) push<M>(ctx, sp, view + 0x5F8, info, 0x74);
    r = M::r32(rel);
    if (r >> 19 & 1) {                          /* translucent */
        for (uint32_t g = 0; g < 4; g++) {
            r = M::r32(rel);
            if (!in_group(r, g)) continue;
            ctx->gpr[3] = view + 0x664 + 84 * g;
            ctx->gpr[4] = info;
            ctx->gpr[5] = view;
            ctx->gpr[6] = r >> 12 & 1;
            ctx->gpr[7] = r >> 11 & 1;
            ctx->gpr[8] = r >> 18 & 1;
            ctx->gpr[9] = r >> 17 & 1;
            ctx->gpr[10] = r >> 6 & 1;
            D3_CALL(M, ctx, 00770BC8);
            if (M::r32(rel) >> 16 & 1) add<M>(ctx, view + 0x7B4 + 12 * g, info);
            if ((M::r32(rel) >> 7 & 1) && g == 1) M::w32(view + 0xF38, M::r32(view + 0xF38) | 0x00800000u);
        }
        if (M::r32(rel) >> 14 & 1) M::w32(R + 0xE8, 1);
        r = M::r32(rel);
    }
    if (r >> 8 & 1)
        for (uint32_t g = 0; g < 4; g++)
            if (in_group(M::r32(rel), g)) {
                ctx->gpr[3] = view + 0x664 + 84 * g;
                ctx->gpr[4] = info;
                ctx->gpr[5] = view;
                D3_CALL(M, ctx, 007716B8);
            }
    if (M::r32(rel) >> 27 & 1) static_decals<M>(ctx, view, proxy, d2);
    r = M::r32(rel);
    Seen out = { false, false };
    if (r >> 30) {
        if (r >> 26 & 1) {                      /* dynamic decals */
            uint32_t opaque = 0, distorted = 0, translucent = 0;
            const int32_t n = (int32_t)M::r32(proxy + 0x64);
            for (int32_t i = 0; i < n; i++) {
                const uint32_t decal = M::r32(M::r32(proxy + 0x60) + (uint32_t)i * 4);
                if (!decal) continue;
                const uint32_t f = M::r32(decal + 0x1B4);
                opaque |= f >> 30;
                distorted |= f >> 29 & 1;
                translucent |= f >> 28 & 1;
            }
            if (opaque | distorted | translucent)
                for (uint32_t g = 0; g < 4; g++) {
                    if (!in_group(M::r32(rel), g)) continue;
                    if (translucent) add<M>(ctx, view + 0x7B4 + 12 * g, info);
                    if (opaque) push<M>(ctx, sp, view + 0x604 + 12 * g, info, 0x7C);
                    if (distorted) push<M>(ctx, sp, view + 0x634 + 12 * g, info, 0x80);
                }
        }
        set_bit<M>(view + 0x528, (int32_t)id);
        out.marked = true;
        if (M::r32(info + 0x34) >> 13 & 1) {    /* 0061B864: static meshes to be put into the draw lists first */
            ctx->gpr[3] = info;
            D3_CALL(M, ctx, 0061B864);
        }
        uint32_t lit_decals = 0;                /* 0018E71C */
        for (uint32_t l = 0; l < 24 && !lit_decals; l += 12) {
            const int32_t n = (int32_t)M::r32(proxy + 0x58 + l);
            for (int32_t i = 0; i < n; i++)
                if (M::r32(M::r32(M::r32(proxy + 0x54 + l) + (uint32_t)i * 4) + 0x1B4) >> 25 & 1) {
                    lit_decals = 1;
                    break;
                }
        }
        if (lit_decals) lit_decals = M::r32(rel) >> 26 & 1;
        lights<M>(ctx, sp, view, info, rel, lit_decals);
        const float now = d3_rf<M>(R + 0x30), then = d3_rf<M>(R + 0x34);
        const float since = now - then;
        const float edge = since - k<M>(0x0061BD74, 9.999999747378752e-06f);
        if (!(d3_rf<M>(info + 0xD0) >= edge)) d3_wf<M>(info + 0xD4, now);
        d3_wf<M>(info + 0xD0, now);
        left_f1<M>(ctx, now);
        if (unoccluded) {
            const uint32_t component = M::r32(info + 8);
            d3_wf<M>(component + 0x1D0, now);
            if (const uint32_t owner = M::r32(info + 0xC)) d3_wf<M>(owner + 0xE0, now);
            if (state && (int32_t)M::r32(state + 8) > 0) {
                ctx->gpr[3] = sp + 0x84;
                ctx->gpr[4] = state + 652;
                ctx->gpr[5] = component;
                ctx->gpr[6] = 0;
                D3_CALL(M, ctx, 012A7620);
                left_f1<M>(ctx, d3_rf<M>(R + 0x30));
            }
            if (const uint32_t p = M::r32(info + 4))
                for (uint32_t l = 0; l < 24; l += 12)
                    for (int32_t i = 0; i < (int32_t)M::r32(p + 0x58 + l); i++) {
                        const uint32_t decal = M::r32(M::r32(p + 0x54 + l) + (uint32_t)i * 4);
                        if (!decal) continue;
                        if (const uint32_t owner = M::r32(decal)) d3_wf<M>(owner + 0x1D0, now);
                    }
        }
    }
    out.relevant = M::r32(rel) >> 9 & 1;
    return out;
}

/* ---- one primitive, in every view: 0061D540 -------------------------------- */
/* The frustums of the views met so far. */
struct Frustums {
    enum { kMost = 4 };
    uint32_t have = 0;
    Planes f[kMost];
    Planes spare;
    template <class M> inline Planes& of(uint32_t i, uint32_t view)
    {
        if (i >= kMost) {
            planes_start<M>(spare, view);
            return spare;
        }
        if (!(have >> i & 1)) {
            planes_start<M>(f[i], view);
            have |= 1u << i;
        }
        return f[i];
    }
};

/* Squared distance from the view's origin to the box: the parts are added in the original's order. */
template <class M> inline float box_distance(V4 v, V4 o, V4 e)
{
    const V4 lo = o - e, hi = o + e;
    const V4u in_front = (V4u)(v < lo), past = (V4u)(v > hi);
    const V4u low = in_front | (~(V4u)(v >= lo) & (V4u){ ~0u, 0, ~0u, 0 });      /* (what a NaN does) */
    const V4u high = past | (~(V4u)(v <= hi) & (V4u){ 0, 0, ~0u, 0 });
    const V4 t = (V4)(((V4u)(v - hi) & high & ~low) | ((V4u)(v - lo) & low));
    float d = t[0] * t[0];
    if constexpr (M::overlay) {
        const V4u out = low | high;
        if (!out[0]) d = d3_rf<M>(0x004C8E68);
        if (out[1]) d = fma1(t[1], t[1], d);
        if (out[2]) d = fma1(t[2], t[2], d);
        return d;
    }
    return fma1(t[2], t[2], fma1(t[1], t[1], d));
}

/* Is the component in the view's set of hidden ones? */
template <class M> inline bool hidden(uint32_t view, uint32_t component)
{
    const uint32_t size = M::r32(view + 0x168);
    if (!size) return false;
    const uint32_t far_away = M::r32(view + 0x164);
    uint32_t i = M::r32((far_away ? far_away : view + 0x160) + (pointer_hash(component) & (size - 1)) * 4);
    if (i == ~0u) return false;
    const uint32_t list = M::r32(view + 0x130);
    for (;;) {
        const uint32_t at = list + i * 12;
        if (M::r32(at) == component) return at != 0;
        i = M::r32(at + 4);
        if (i == ~0u) return false;
    }
}

/* sp: r1 in 0061D540's frame (0x160 bytes). mask: a bit for each view it may be seen in; inside: ... whose frustum holds
 * all of it. Returns the views in which its children are to be drawn instead. */
template <class M> inline uint32_t primitive(ppu_context* ctx, uint64_t sp, uint32_t R, uint32_t c, uint32_t mask, uint32_t inside, uint64_t depth,
                                             Frustums& frustums)
{
    const int32_t views = (int32_t)M::r32(R + 0x5C);
    if (views <= 0) return 0;
    const uint32_t info = M::r32(c);
    const int32_t children = (int32_t)M::r32(c + 0x4C);
    const V4 A = ld4<M>(c + 0x10), B = ld4<M>(c + 0x20);
    const V4 o = A, e = V4_SHUF(A, B, 3, 4, 5, 5);
    const float g = d3_rf<M>(kDistanceScale);
    float most = d3_rf<M>(c + 0x30) * (g * g);
    const float cap = d3_rf<M>(R + 0xD0);
    most = most - cap >= 0.0f ? cap : most;
    const float least = B[3];
    const uint32_t fades = M::r32(kFades);
    uint32_t view = M::r32(R + 0x58), instead = 0, seen_in = 0;
    uint64_t bit = 1;
    bool relevant = false;
    for (int32_t i = 0; i < views; i++, view += kViewSize, bit <<= 1) {
        if (children > 0) set_bit<M>(view + 0x544, (int32_t)M::r32(info + 0x1C));
        const uint32_t state = M::r32(view + 4);
        const float d2 = box_distance<M>(ld4<M>(view + 0x370), o, e);
        const bool far_off = !(d2 <= most), close = !(d2 >= least);
        bool swap = false;
        float f1 = least;
        if (!M::r32(view + 0x504)) {
            f1 = d3_rf<M>(c + 0x3C);
            swap = !(d2 >= f1) && children != 0;
        }
        left_f1<M>(ctx, f1);
        const bool draws = !far_off && (bit & mask) && !swap && !close;
        bool fading = false;
        if (fades && state) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = R;
            ctx->gpr[4] = view;
            ctx->gpr[5] = depth;
            ctx->gpr[6] = draws;
            ctx->gpr[7] = c;
            D3_CALL(M, ctx, 0061D070);
            fading = (uint32_t)ctx->gpr[3] != 0;
        }
        if (swap) instead |= (uint32_t)bit & 0xFF;
        if (!fading && !draws) continue;
        if (!(bit & inside) && !sphere_and_box<M>(frustums.of<M>(i, view), o, e, d3_rf<M>(c + 0x28))) continue;
        ctx->gpr[1] = sp;
        if constexpr (!M::overlay) {            /* what it takes to note it, while the occlusion query runs */
            const uint32_t proxy = M::r32(c + 4);
            prefetch<M>(info + 0x1C);
            prefetch<M>(info + 0x94);
            prefetch<M>(info + 0xD0);
            prefetch<M>(proxy);
            prefetch<M>(proxy + 0x64);
            prefetch<M>(M::r32(c + 8) + 0x1D0);
        }
        uint32_t bounds = c + 0x10;
        if (M::r32(c + 0x44) >> 20 & 1) {       /* it has bounds of its own for the occlusion query */
            const uint32_t proxy = M::r32(M::r32(c) + 4);
            ctx->gpr[3] = sp + 0x98;
            ctx->gpr[4] = proxy;
            vcall<M>(ctx, proxy, 0x70);
            bounds = (uint32_t)sp + 0x98;
        }
        const float grow = k<M>(0x004C8E6C, 1.1f);
        uint32_t unoccluded = state == 0;
        if (!state) left_f1<M>(ctx, fma1(d3_rf<M>(bounds + 0x18), grow, grow));
        if (state) {
            const uint32_t q = (uint32_t)sp + 0xB4;
            M::w32(q, c);
            M::move(q + 4, bounds, 12);
            d3_wf<M>(q + 16, fma1(d3_rf<M>(bounds + 0xC), grow, grow));
            d3_wf<M>(q + 20, fma1(d3_rf<M>(bounds + 0x10), grow, grow));
            d3_wf<M>(q + 24, fma1(d3_rf<M>(bounds + 0x14), grow, grow));
            d3_wf<M>(q + 28, fma1(d3_rf<M>(bounds + 0x18), grow, grow));
            M::w32((uint32_t)sp + 0x78, 0);
            ctx->gpr[3] = state;
            ctx->gpr[4] = q;
            ctx->gpr[5] = view;
            ctx->fpr[1] = d3_rf<M>(R + 0x38);
            ctx->gpr[7] = M::r32(R + 0xEC);
            ctx->gpr[8] = sp + 0x78;
            D3_CALL(M, ctx, 012A82E8);
            if ((uint32_t)ctx->gpr[3]) continue;
            unoccluded = M::r32((uint32_t)sp + 0x78);
        }
        if (hidden<M>(view, M::r32(c + 8))) continue;
        const Seen s = seen<M>(ctx, sp - 0x180, R, (uint32_t)i, view, c, d2, unoccluded);
        ctx->gpr[1] = sp;
        if (s.marked) seen_in |= (uint32_t)bit;
        relevant |= s.relevant;
    }
    if (relevant) {
        const uint32_t proxy = M::r32(c + 4);
        const uint32_t code = M::r32(M::r32(M::r32(proxy) + 0x30));
        if (code == 0x00018EF0) return instead;     /* an empty function */
        ctx->gpr[3] = proxy;
        ctx->gpr[4] = R + 8;
        ctx->gpr[5] = seen_in;
        ctx->gpr[6] = (uint64_t)(int64_t)(int32_t)M::r32(R + 0xD4);
        d3_icall<M>(ctx, code);
    }
    return instead;
}

/* ---- primitives with their children: 0061DB80 ------------------------------ */
/* sp: r1 before 0061DB80's frame (0xC0 bytes). */
template <class M> inline void with_children(ppu_context* ctx, uint64_t sp, uint32_t R, uint32_t c, uint32_t mask, uint32_t inside, uint64_t depth,
                                             Frustums& frustums);
template <class M> __attribute__((noinline)) void list(ppu_context* ctx, uint64_t sp, uint32_t R, uint32_t array, int32_t n, uint32_t mask,
                                                      uint32_t inside, uint64_t depth, Frustums& frustums)
{
    for (int32_t i = 0; i < n; i++) with_children<M>(ctx, sp, R, M::r32(array + (uint32_t)i * 4), mask, inside, depth, frustums);
}
template <class M> inline void with_children(ppu_context* ctx, uint64_t sp, uint32_t R, uint32_t c, uint32_t mask, uint32_t inside, uint64_t depth,
                                             Frustums& frustums)
{
    const uint32_t instead = primitive<M>(ctx, sp - 0xC0 - 0x160, R, c, mask, inside, depth, frustums);
    const int32_t n = (int32_t)M::r32(c + 0x4C);
    if (n > 0)
        list<M>(ctx, sp - 0xC0, R, M::r32(c + 0x48), n, instead & 0xFF, inside, (uint64_t)(int64_t)(int32_t)(uint32_t)(depth + 1), frustums);
}

/* ---- the scene's octree: 0061DC70 ------------------------------------------ */
/* 00010390: room for how many elements, when there are n and room for max */
inline int32_t slack(int32_t n, int32_t max, uint32_t size)
{
    if (max > n) {
        const uint32_t unused = (uint32_t)max - (uint32_t)n;
        const bool much = unused * size >= 0x4000u, third = (int32_t)(uint32_t)(n * 3ll) < (int32_t)((uint32_t)max << 1);
        return (much || third) && (unused > 64 || n == 0) ? n : max;
    }
    if (n <= 0) return 0;
    if (max == 0 && n <= 4) return 4;
    if (max == 0 && n <= 6) return 6;
    const int32_t m = (int32_t)((uint32_t)n + (uint32_t)((int32_t)((uint32_t)n * 3u) / 8) + 16u);
    return n > m ? 0x7FFFFFFF : m;
}

/* The nodes to be looked at, 64 bytes each, in the memory stack. Their bytes stay there. */
struct Nodes {
    uint32_t data = 0;
    int32_t n = 0, max = 0;

    /* 0128EB88's and the walk's own change of size; `keep`: how many nodes there are to be kept. sp: the frame of the
     * function that calls 0013D9C0. */
    template <class M> void resize(ppu_context* ctx, uint64_t sp, int32_t room, int32_t keep)
    {
        const uint32_t old = data;
        max = room;
        if (!room) return;
        const uint32_t bytes = (uint32_t)room << 6;
        uint32_t at = (M::r32(kMemStack) + 15) & ~15u;
        if (at + bytes > M::r32(kMemStack + 4)) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = kMemStack;
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(bytes + 16);
            D3_CALL(M, ctx, 0013D9C0);
            at = (M::r32(kMemStack) + 15) & ~15u;
        }
        M::w32(kMemStack, at + bytes);
        data = at;
        if (old && keep) M::move(at, old, (uint32_t)(room > keep ? keep : room) << 6);
    }
    template <class M> uint32_t one_more(ppu_context* ctx, uint64_t sp)
    {
        const int32_t i = n++;
        if (n > max) resize<M>(ctx, sp - 0xA0, slack(n, max, 64), i);
        return data + ((uint32_t)i << 6);
    }
};

/* sp: r1 in 0061DC70's frame (0x230 bytes). */
template <class M> inline void tree(ppu_context* ctx, uint64_t sp, uint32_t R)
{
    const uint32_t scene = M::r32(R);
    const int32_t views = (int32_t)M::r32(R + 0x5C);
    const uint32_t all = (views & 32 ? 0u : 1u << (views & 31)) - 1;
    uint32_t node = scene + 18528;
    V4 centre = v4_ld<M>(scene + 19936), sizes = v4_ld<M>(scene + 19968);
    Nodes nodes;
    Frustums frustums;
    const float k0 = k<M>(0x00F29668, 0.5f), k1 = k<M>(0x00F2966C, 1.0625f);
    while (node) {
        const V4u bits = (V4u)sizes;
        const uint32_t in = bits[2], out = bits[3];
        const bool known = (in | out) == all;
        const float size = sizes[0], step = sizes[1];
        float half = 0, rest = 0, first[3], second[3];
        bool ready = false;
        if constexpr (!M::overlay)
            for (uint32_t child = 0; child < 8; child++) prefetch<M>(M::r32(node + 0x550 + child * 4) + 0x570);
        for (uint32_t child = 0; child < 8; child++) {
            const uint32_t at = M::r32(node + 0x550 + child * 4);
            if (!at || M::r32(at + 0x570) < 2) continue;
            if (known) {
                const uint32_t to = nodes.one_more<M>(ctx, sp);
                if (!to) continue;
                const V4 none = { 0, 0, 0, 1.0f };
                M::w32(to, at);
                v4_st<M>(to + 16, none);
                v4_st<M>(to + 32, none);
                const float left = (float)ctx->fpr[1];
                uint32_t f1;
                memcpy(&f1, &left, 4);
                v4_st<M>(to + 48, (V4)(V4u){ f1, f1, in, out });
                continue;
            }
            if (!ready) {
                /* where the children's middles lie: the table holds -1 and 1 */
                const float minus = d3_rf<M>(0x0199B960), plus = d3_rf<M>(0x0199B964);
                for (int a = 0; a < 3; a++) {
                    first[a] = fma1(step, minus, centre[a]);
                    second[a] = fma1(step, plus, centre[a]);
                }
                half = size * k0 * k1;
                rest = size - half;
                ready = true;
            }
            const V4 o = { child & 4 ? second[0] : first[0], child & 2 ? second[1] : first[1], child & 1 ? second[2] : first[2], 0 };
            uint32_t now_in = in, now_out = out, bit = 1, view = M::r32(R + 0x58);
            left_f1<M>(ctx, half);
            for (int32_t i = 0; i < (int32_t)M::r32(R + 0x5C); i++, bit <<= 1, view += kViewSize) {
                if (bit & (in | out)) continue;
                const int where = cube<M>(frustums.of<M>((uint32_t)i, view), o, size);
                if (where == 0) now_out |= bit;
                else if (where == 2) now_in |= bit;
            }
            if (now_out == all) continue;
            const uint32_t to = nodes.one_more<M>(ctx, sp);
            if (!to) continue;
            M::w32(to, at);
            v4_st<M>(to + 16, o);
            v4_st<M>(to + 32, (V4){ size, size, size, 0 });
            const V4 s = { half, rest, 0, 0 };
            V4u w = (V4u)s;
            w[2] = now_in, w[3] = now_out;
            v4_st<M>(to + 48, (V4)w);
        }
        const uint32_t inside = in & 0xFF, mask = ~out & 0xFF;
        if constexpr (!M::overlay) {            /* the next node to be looked at */
            if (nodes.n) {
                const uint32_t next = M::r32(nodes.data + ((uint32_t)(nodes.n - 1) << 6));
                prefetch<M>(next + 0x540);
                prefetch<M>(next + 0x570);
                prefetch<M>(next);
                prefetch<M>(next + 64);
            }
        }
        for (int32_t i = 0; i < (int32_t)M::r32(node + 0x544); i++) {
            const uint32_t far_away = M::r32(node + 0x540);
            const uint32_t c = (far_away ? far_away : node) + (uint32_t)i * 84;
            if constexpr (!M::overlay) {
                prefetch<M>(c + 168);
                prefetch<M>(c + 168 + 64);
            }
            with_children<M>(ctx, sp, R, c, mask, inside, 0, frustums);
        }
        if (!nodes.n) break;
        const int32_t left = nodes.n - 1;
        const uint32_t from = nodes.data + ((uint32_t)left << 6);
        node = M::r32(from);
        centre = v4_ld<M>(from + 16);
        sizes = v4_ld<M>(from + 48);
        nodes.n = left;
        const int32_t room = slack(left, nodes.max, 64);
        if (room != nodes.max) nodes.resize<M>(ctx, sp, room, left);
    }
}
}  // namespace vis
