/*
 * The values a material's shaders get: small trees of expressions (parameters,
 * constants, time, sums, sines), worked out on the CPU for each draw.
 *
 *   Env<M> e; e.begin(ctx, context, sp);
 *   number(e, expression, sp, v)   virtual slot 0x10: the lanes it writes go to v;
 *                                  returns which (bit 0 = x). sp: the r1 the
 *                                  virtual function would be called with
 *   texture(e, expression, material, sp)   virtual slot 0x20: the texture
 *   update(...)                    00182F74: all of a material's values
 *
 * An expression's children are called with the same stack as in the guest, and a
 * class not known here (floor, ceil, fmod, ...) goes to its own virtual function.
 *
 * Expressions:  +00 vtable.
 *   vector    +08 name, +10 its value when nobody has the name
 *   scalar    +08 name, +10 the same
 *   texture   +08 index in the material's list, +14 texture set in its place, +18 name
 *   others    +08 first child, +0C second, +10 what to do (byte), or how many
 *             lanes come from the first (append)
 * A material's set:  +00 vectors (pointer, number), +0C scalars, +18 textures.
 * The cache:  +00 the frame it was made in; then (pointer, number, room):
 *             +04 scalars by fours, +10 vectors, +1C textures.
 * The context:  +00 proxy, +04 material, +08 time, +0C real time, +10 view
 *               (+58 its frame).
 */
#pragma once
#include "d3/material_lookup.h"
#include "d3/v4.h"
#include "d3/light_volume.h"

namespace uexpr {
enum : uint32_t {
    kConstant = 0x0165AD00, kTime = 0x0165AD28, kRealTime = 0x0165AD50, kVector = 0x0165AD78, kScalar = 0x0165ADA0,
    kTextureParameter = 0x0165ADC8, kTexture = 0x0163A090, kSine = 0x0165AE28, kSqrt = 0x0165AE50, kLength = 0x0165AE78,
    kMath = 0x0165AEA0, kFrac = 0x0165AF10, kAppend = 0x0165AF38, kMin = 0x0165AF60, kMax = 0x0165AF88, kClamp = 0x0165AFB0,
    kBlack = 0x01A0C2F8,        /* 0, 0, 0, 1: what a child starts with */
    kSmall = 0x00FD8488,        /* in the code: 1e-5, -1e-5, 0 */
    kNoTexture = 0x019911E4,    /* set when a texture's index is out of range */
    kWhite = 0x01A1CBD0,        /* the texture for none */
};

template <class M> inline V4 ld(uint32_t ea)
{
    V4b b;
    M::rd(ea, &b, 16);
    return (V4)v4_swap(b);
}
template <class M> inline void st(uint32_t ea, V4 v)
{
    const V4b b = v4_swap((V4b)v);
    M::wr(ea, &b, 16);
}
inline V4 at_least_zero(V4 test, V4 yes, V4 no) { return v4_sel(no, yes, (V4u)(test >= 0.0f)); }      /* fsel */

/* A NaN that comes out of numbers (inf - inf, 0 * inf) is 7FC00000 in the lifted code, and FFC00000 on x86; one that was
 * an operand stays as it is. (A square root's is FFC00000 in both.) */
inline V4 fix(V4 v, V4 a, V4 b)
{
    if (__builtin_expect(v4_bits((V4u)(v != v)) != 0, 0))
        v = (V4)((V4u)v & ~(0x80000000u & (V4u)((V4u)v == 0xFFC00000u) & (V4u)(a == a) & (V4u)(b == b)));
    return v;
}
inline float fix1(float f, float a, float c, float b)
{
    if (__builtin_expect(f != f, 0)) return fix(v4_splat(f), v4_splat(a == a ? c : a), v4_splat(b))[0];
    return f;
}
inline float madd(float a, float c, float b) { return fix1(d3v::fma1(a, c, b), a, c, b); }

/*
 * The parameters of one proxy and its parents by name, for many names: each list is read only once, as far as it has
 * been looked through, and what was passed is in a small hash table. The same answers as material_lookup::find.
 */
template <class M, class K> struct Names {
    enum { kSlots = 128, kMost = 80 };
    uint64_t key[kSlots];       /* as it lies in memory; 0: none */
    uint32_t at[kSlots];
    int used;
    uint32_t element, left;     /* what is not looked through of the level's list */
    int level;                  /* -1: not begun */

    static inline uint32_t slot(uint64_t raw) { return (uint32_t)((raw * 0x9E3779B97F4A7C15ull) >> 57); }
    inline void clear()
    {
        memset(key, 0, sizeof key);
        used = 0;
        left = 0;
    }
};
template <class M> struct Params {
    enum { kLevels = 8, kMore = 0, kNothing, kUsable, kOther };
    uint32_t lv[kLevels];       /* the instances' proxies */
    int levels, end;            /* above them: kMore not looked yet, kNothing, kUsable a material, kOther */
    uint32_t top, top_vt;       /* kOther: the proxy there and its vtable, */
    int up;                     /* so many levels up */
    Names<M, material_lookup::Vector> vectors;
    Names<M, material_lookup::Scalar> scalars;
    Names<M, material_lookup::Texture> textures;

    inline void begin(uint32_t proxy)
    {
        levels = 0;
        end = kMore;
        vectors.level = scalars.level = textures.level = -1;
        look(proxy);
    }
    inline void look(uint32_t proxy)
    {
        const uint32_t vt = M::r32(proxy);
        if (vt == material_lookup::kProxyInstance && levels < kLevels) lv[levels++] = proxy;
        else if (vt == material_lookup::kProxyMaterial && material_lookup::usable_resource<M>(proxy)) end = kUsable;
        else {
            end = kOther;
            top = proxy;
            top_vt = vt;
            up = levels;
        }
    }
    __attribute__((noinline)) void climb(ppu_context* ctx, uint64_t sp)
    {
        uint64_t at = sp - 0xA0 * (uint64_t)(levels - 1);
        const uint32_t p = material_lookup::parent_proxy<M>(ctx, lv[levels - 1], at);
        if (p) look(p);
        else end = kNothing;
    }
    inline auto& of(material_lookup::Vector*) { return vectors; }
    inline auto& of(material_lookup::Scalar*) { return scalars; }
    inline auto& of(material_lookup::Texture*) { return textures; }

    /* The element with this name (its value is at +8); 1: the value is in the buffer, 0: there is none. */
    template <class K> inline uint32_t find(ppu_context* ctx, uint64_t raw, uint32_t buf, uint64_t context, uint64_t sp)
    {
        auto& n = of((K*)nullptr);
        if (__builtin_expect(n.level < 0, 0)) {
            n.clear();
            n.level = 0;
            if (levels) open<K>(n);
        }
        if (__builtin_expect(!raw, 0)) return slow<K>(ctx, raw, buf, context, sp);
        uint32_t h = n.slot(raw);
        for (;; h = (h + 1) & (n.kSlots - 1)) {
            if (n.key[h] == raw) return n.at[h];
            if (!n.key[h]) break;
        }
        for (;;) {
            while (n.left) {
                const uint32_t e = n.element;
                uint64_t k;
                M::rd(e, &k, 8);
                n.element = e + K::size;
                n.left--;
                if (k == raw) {
                    n.key[h] = k;
                    n.at[h] = e;
                    if (__builtin_expect(++n.used > n.kMost, 0)) return full<K>(n, ctx, raw, buf, context, sp);
                    return e;
                }
                if (__builtin_expect(!k, 0)) continue;
                uint32_t i = n.slot(k);
                while (n.key[i] && n.key[i] != k) i = (i + 1) & (n.kSlots - 1);
                if (!n.key[i]) {
                    n.key[i] = k;
                    n.at[i] = e;
                    if (__builtin_expect(++n.used > n.kMost, 0)) return full<K>(n, ctx, raw, buf, context, sp);
                    if (i == h) h = reseat(n, raw);
                }
            }
            if (n.level + 1 >= levels) {
                if (end == kMore) climb(ctx, sp);
                if (n.level + 1 >= levels) break;
            }
            n.level++;
            open<K>(n);
        }
        if (end == kNothing) return 0;
        const uint64_t name = __builtin_bswap64(raw);
        if (end == kUsable) return material_lookup::material_has<M, K>(name, buf);
        const uint64_t at = sp - 0xA0 * (uint64_t)up;
        return top_vt == material_lookup::kProxyInstance ? material_lookup::find_from<M, K>(ctx, top, true, name, buf, context, at)
                                                         : material_lookup::ask<M>(ctx, top, top_vt, K::slot, name, buf, context, at) ? 1 : 0;
    }
    template <class N> static inline uint32_t reseat(N& n, uint64_t raw)
    {
        uint32_t h = n.slot(raw);
        while (n.key[h]) h = (h + 1) & (n.kSlots - 1);
        return h;
    }
    template <class K, class N> inline void open(N& n)
    {
        const uint32_t p = lv[n.level];
        const int32_t c = (int32_t)M::r32(p + K::cnt);
        n.left = c > 0 ? (uint32_t)c : 0;
        if (c > 0) n.element = M::r32(p + K::arr);
    }
    /* the table is full: start again, and search in order */
    template <class K, class N> __attribute__((noinline)) uint32_t full(N& n, ppu_context* ctx, uint64_t raw, uint32_t buf, uint64_t context, uint64_t sp)
    {
        n.level = -1;
        return slow<K>(ctx, raw, buf, context, sp);
    }
    template <class K> __attribute__((noinline)) uint32_t slow(ppu_context* ctx, uint64_t raw, uint32_t buf, uint64_t context, uint64_t sp)
    {
        const uint32_t proxy = levels ? lv[0] : top;
        if (!levels && end == kUsable) return material_lookup::material_has<M, K>(__builtin_bswap64(raw), buf);
        return material_lookup::find<M, K>(ctx, proxy, __builtin_bswap64(raw), buf, context, sp) ? 1 : 0;
    }
};

template <class M> struct Env {
    ppu_context* ctx;
    uint64_t context;           /* r4 of a slot 0x10 */
    uint32_t buf;               /* 16 bytes of guest memory for what is asked for through a pointer */
    V4 black;
    bool have_black;
    bool have_names;
    Params<M> names;

    inline void begin(ppu_context* c, uint64_t context_, uint32_t buf_)
    {
        ctx = c;
        context = context_;
        buf = buf_;
        have_black = have_names = false;
    }
    inline V4 start()
    {
        if (!have_black) {
            black = ld<M>(kBlack);
            have_black = true;
        }
        return black;
    }
    template <class K> inline uint32_t find(uint32_t name_at, uint64_t sp)
    {
        if (!have_names) {
            names.begin(M::r32((uint32_t)context));
            have_names = true;
        }
        uint64_t raw;
        M::rd(name_at, &raw, 8);
        return names.template find<K>(ctx, raw, buf, context, sp);
    }
};

/* the virtual function itself, its result in the buffer */
template <class M> __attribute__((noinline)) uint32_t other(Env<M>& e, uint32_t expr, uint32_t vt, uint64_t sp, V4& v)
{
    ppu_context* ctx = e.ctx;
    const uint32_t code = M::r32(M::r32(vt + 0x10));
    st<M>(e.buf, v);
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = sp;
    ctx->gpr[3] = expr;
    ctx->gpr[4] = e.context;
    ctx->gpr[5] = e.buf;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = r1;
    v = ld<M>(e.buf);
    return 15;
}
template <class M> inline float sine(ppu_context* ctx, uint32_t code, float x, uint64_t sp)
{
    if (__builtin_expect(!(__builtin_fabsf(x) < 1e9f), 0)) {
        const uint64_t r1 = ctx->gpr[1];
        ctx->gpr[1] = sp;
        ctx->fpr[1] = x;
        if (code == 0xEDCDA8u) D3_CALL(M, ctx, 00EDCDA8);
        else D3_CALL(M, ctx, 00EDCC80);
        ctx->gpr[1] = r1;
        return (float)ctx->fpr[1];
    }
    return code == 0xEDCDA8u ? d3_cos<M>(x) : d3_sin<M>(x);
}
/* x without its fraction, as fctidz and fcfid give it (a zero is +0) */
inline V4 whole(V4 x)
{
    V4 r;
    for (int i = 0; i < 4; i++) {
        const double d = x[i];
        int64_t n;
        if (!(d < 9223372036854775808.0)) n = d != d ? INT64_MIN : INT64_MAX;
        else n = d < -9223372036854775808.0 ? INT64_MIN : (int64_t)d;
        r[i] = (float)(double)n;
    }
    return r;
}

template <class M> uint32_t number(Env<M>& e, uint32_t expr, uint64_t sp, V4& v)
{
    const uint32_t vt = M::r32(expr);
    switch (vt) {
    case kConstant:
        v = ld<M>(expr + 8);
        return 15;
    case kTime:
        v[0] = d3_rf<M>((uint32_t)e.context + 8);
        return 1;
    case kRealTime:
        v[0] = d3_rf<M>((uint32_t)e.context + 0xC);
        return 1;
    case kScalar: {
        M::w32(e.buf, ((V4u)v)[0]);
        const uint32_t at = e.template find<material_lookup::Scalar>(expr + 8, sp - 0x80);
        v = v4_splat(d3_rf<M>(at > 1 ? at + 8 : at ? e.buf : expr + 0x10));
        return 15;
    }
    case kVector: {
        M::fill(e.buf, 0, 16);
        const uint32_t at = e.template find<material_lookup::Vector>(expr + 8, sp - 0x80);
        v = ld<M>(at > 1 ? at + 8 : at ? e.buf : expr + 0x10);
        return 15;
    }
    case kMath: {
        const uint32_t op = M::r8(expr + 0x10);
        if (op > 4) return other(e, expr, vt, sp, v);
        V4 a = e.start(), b = a;
        sp -= 0xD0;
        number(e, M::r32(expr + 8), sp, a);
        number(e, M::r32(expr + 0xC), sp, b);
        switch (op) {
        case 0: v = fix(a + b, a, b); break;
        case 1: v = fix(a - b, a, b); break;
        case 2: v = fix(a * b, a, b); break;
        case 3: {
            const float small = d3_rf<M>(kSmall), minus = d3_rf<M>(kSmall + 4), zero = d3_rf<M>(kSmall + 8);
            const V4 least = at_least_zero(b - v4_splat(zero), v4_splat(small), v4_splat(minus));
            const V4 size = (V4)((V4u)b & 0x7FFFFFFFu);
            const V4 by = v4_sel(least, b, (V4u)(size >= v4_splat(small)));
            v = fix(a / by, a, by);
            break;
        }
        default: {
            float d = fix1(a[1] * b[1], a[1], b[1], 0);
            d = madd(a[0], b[0], d);
            d = madd(a[2], b[2], d);
            v = v4_splat(madd(a[3], b[3], d));
        }
        }
        return 15;
    }
    case kSine: {
        V4 a = e.start();
        sp -= 0x90;
        number(e, M::r32(expr + 8), sp, a);
        v[0] = sine<M>(e.ctx, M::r32(expr + 0xC) ? 0xEDCDA8u : 0xEDCC80u, a[0], sp);
        return 1;
    }
    case kSqrt: {
        V4 a = e.start();
        number(e, M::r32(expr + 8), sp - 0x90, a);
        v[0] = __builtin_sqrtf(a[0]);
        return 1;
    }
    case kLength: {
        V4 a = e.start();
        number(e, M::r32(expr + 8), sp - 0x90, a);
        v[0] = __builtin_sqrtf(madd(a[2], a[2], madd(a[0], a[0], fix1(a[1] * a[1], a[1], a[1], 0))));
        return 1;
    }
    case kFrac: {
        V4 a = e.start();
        number(e, M::r32(expr + 8), sp - 0x90, a);
        v = a - whole(a);
        return 15;
    }
    case kAppend: {
        V4 a = e.start(), b = a;
        sp -= 0xB0;
        number(e, M::r32(expr + 8), sp, a);
        number(e, M::r32(expr + 0xC), sp, b);
        const uint32_t n = M::r32(expr + 0x10);
        for (uint32_t i = 0; i < 4; i++) v[i] = i < n ? a[i] : b[i - n];
        return 15;
    }
    case kMin:
    case kMax: {
        V4 a = e.start(), b = a;
        sp -= 0xB0;
        number(e, M::r32(expr + 8), sp, a);
        number(e, M::r32(expr + 0xC), sp, b);
        v = vt == kMin ? at_least_zero(a - b, b, a) : at_least_zero(a - b, a, b);
        return 15;
    }
    case kClamp: {
        V4 lo = e.start(), hi = lo, x = lo;
        sp -= 0xE0;
        number(e, M::r32(expr + 0xC), sp, lo);
        number(e, M::r32(expr + 0x10), sp, hi);
        number(e, M::r32(expr + 8), sp, x);
        v = at_least_zero(x - lo, at_least_zero(x - hi, hi, x), lo);
        return 15;
    }
    default:
        return other(e, expr, vt, sp, v);
    }
}

/* Slot 0x20 (the context, the material, where to): the texture, or 0. */
template <class M> uint32_t texture(Env<M>& e, uint32_t expr, uint32_t material, uint64_t sp)
{
    const uint32_t vt = M::r32(expr);
    if (vt != kTextureParameter && vt != kTexture) {
        ppu_context* ctx = e.ctx;
        const uint32_t code = M::r32(M::r32(vt + 0x20));
        M::w32(e.buf, 0);
        const uint64_t r1 = ctx->gpr[1];
        ctx->gpr[1] = sp;
        ctx->gpr[3] = expr;
        ctx->gpr[4] = e.context;
        ctx->gpr[5] = material;
        ctx->gpr[6] = e.buf;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = r1;
        return M::r32(e.buf);
    }
    if (const uint32_t instead = M::r32(expr + 0x14)) return M::r32(instead + 0xA8);
    if (vt == kTextureParameter) {
        M::w32(e.buf, 0);
        uint32_t at = e.template find<material_lookup::Texture>(expr + 0x18, sp - 0x90);
        if (at > 1) {
            if (const uint32_t t = M::r32(at + 8)) return M::r32(t + 0xA8);
            at = e.names.template slow<material_lookup::Texture>(e.ctx, __builtin_bswap64(M::r64(expr + 0x18)), e.buf, e.context, sp - 0x90);
        }
        if (at) return M::r32(e.buf);
    }
    const int32_t i = (int32_t)M::r32(expr + 8);
    if (i < 0 || i >= (int32_t)M::r32(material + 8)) {
        if (!M::r32(kNoTexture)) M::w32(kNoTexture, 1);
        return 0;
    }
    const uint32_t t = M::r32(M::r32(material + 4) + (uint32_t)i * 4);
    return t ? M::r32(t + 0xA8) : 0;
}

/* 00182F74(cache, set, context, force): every value of a material, unless the cache has this frame's. `sp`: the r1 it
 * would be called with. False: an array of the cache has another size, and nothing is done yet. */
template <class M> bool update(ppu_context* ctx, uint32_t cache, uint32_t set, uint64_t context64, bool force, uint64_t sp)
{
    const uint32_t context = (uint32_t)context64;
    const uint32_t frame = M::r32(M::r32(context + 0x10) + 0x58);
    if (!force) {
        const uint32_t made = M::r32(cache);
        if (made == frame && made != 0xFFFFFFFFu) return true;
    }
    const int32_t scalars = (int32_t)M::r32(set + 0x10), vectors = (int32_t)M::r32(set + 4), textures = (int32_t)M::r32(set + 0x1C);
    if ((uint32_t)scalars > 0xFFFF || (uint32_t)vectors > 0xFFFF || (uint32_t)textures > 0xFFFF) return false;
    const int32_t fours = (scalars + 3) / 4;   // after the check: a corrupt count would overflow the sum
    if ((int32_t)M::r32(cache + 0xC) != fours || (int32_t)M::r32(cache + 0x18) != vectors || (int32_t)M::r32(cache + 0x24) != textures)
        return false;
    M::w32(cache, frame);
    sp -= 0x130;
    Env<M> e;
    e.begin(ctx, context64, (uint32_t)sp + 0x74);
    const V4 none = {0, 0, 0, 0};

    M::w32(cache + 8, (uint32_t)fours);
    if (scalars) {
        uint32_t from = M::r32(set + 0xC), to = M::r32(cache + 4);
        for (int32_t left = scalars; left > 0; left -= 4, to += 16) {
            V4 four = {0, 0, 0, 0};
            for (int32_t i = 0; i < 4 && i < left; i++, from += 4) {
                V4 v = none;
                number(e, M::r32(from), sp, v);
                four[i] = v[0];
            }
            st<M>(to, four);
        }
    }
    M::w32(cache + 0x14, (uint32_t)vectors);
    if (vectors) {
        uint32_t from = M::r32(set), to = M::r32(cache + 0x10);
        for (int32_t left = vectors; left; left--, from += 4, to += 16) {
            // the original evaluates each expression straight into its slot: lanes an expression does not write (a
            // FoldedMath that only logs, a texture-class entry, Floor/Ceil/Abs of a one-lane child) keep last frame's
            V4 v = ld<M>(to);
            (void)number(e, M::r32(from), sp, v);
            st<M>(to, v);
        }
    }
    M::w32(cache + 0x20, (uint32_t)textures);
    if (textures) {
        uint32_t from = M::r32(set + 0x18), to = M::r32(cache + 0x1C);
        const uint32_t material = M::r32(context + 4);
        for (int32_t left = textures; left; left--, from += 4, to += 4) {
            uint32_t t = texture(e, M::r32(from), material, sp);
            if (!t) t = M::r32(kWhite);
            M::w32(to, t);
        }
    }
    return true;
}
}  // namespace uexpr
