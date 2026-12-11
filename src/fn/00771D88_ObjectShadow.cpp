// D3FN 00771D88 ObjectShadow ret=none unused=r3,f1 depth=8
// FSceneRenderer::CreateProjectedShadow: the shadow one light (r4 +C) makes of one object (r4 +10). How large it is on the
// screen decides its resolution and how far it is faded out; then the shadow, and the one cast on what does not move, are
// made, and the object and all attached to it added to them.
//
// More than two views go to the lifted body. r6: the list of the light's shadows of the whole scene. The frame of the original is
// kept where called functions read it: +90 what the light says of the shadow (+1A8 its ratio of sides), +1EC the attached
// objects, +1F8 and +20C how faded for each view, +220 the bounds, +23C the same for the light.
// f1 stays unused=: the original's is scratch of its size and fade arithmetic, or on later paths what the calls done in
// shadow_object.h (attached, push) leave.
#include "d3/shadow_object.h"

D3_LIFTED_DECL(00771D88);

namespace {
using namespace shadows;
using d3v::fma1;
using d3v::pick;

inline bool dominant(uint8_t type) { return type == 3 || type == 5 || type == 7; }
// a setting of shadow size, held to what the graphics can do
inline int32_t held(int32_t v, int32_t most) { return v < 1 ? 1 : most > v ? v : most; }
inline float root(float v) { return (float)__builtin_sqrt((double)v); }

template <class M> float power(ppu_context* ctx, float x, float y)
{
    ctx->fpr[1] = x, ctx->fpr[2] = y;
    D3_CALL(M, ctx, 00A8BE80);
    return (float)ctx->fpr[1];
}

// How much of the shadow is left at a size between "none" and "all" of it.
template <class M> float faded(ppu_context* ctx, int32_t at, int32_t none, int32_t all, float one, float zero)
{
    if (at > all) return one;
    if (at <= none) return zero;
    const float step = one / (float)(double)(int32_t)((uint32_t)all - (uint32_t)none);
    const float low = power<M>(ctx, step, d3_rf<M>(0x01A1317C));
    const float high = power<M>(ctx, (float)(double)(int32_t)((uint32_t)at - (uint32_t)none) * step, d3_rf<M>(0x01A1317C));
    return (high - low) / (one - low);
}

struct Bounds { float v[7]; };          // origin, extent, radius
// 0135F8C8: the bounds of both
template <class M> void unite(Bounds& b, uint32_t other)
{
    float o[7], mid[3], size[3];
    for (int i = 0; i < 7; i++) o[i] = d3_rf<M>(other + i * 4);
    const float half = d3_rf<M>(0x0025ACA0);
    for (int i = 0; i < 3; i++) {
        const float a0 = b.v[i] - b.v[3 + i], a1 = b.v[i] + b.v[3 + i], c0 = o[i] - o[3 + i], c1 = o[i] + o[3 + i];
        float lo = pick(a0 - a1, a1, a0), hi = pick(a0 - a1, a0, a1);
        lo = pick(lo - c0, c0, lo), hi = pick(hi - c0, hi, c0);
        lo = pick(lo - c1, c1, lo), hi = pick(hi - c1, hi, c1);
        size[i] = (hi - lo) * half;
        mid[i] = lo + size[i];
    }
    const float ax = b.v[0] - mid[0], ay = b.v[1] - mid[1], az = b.v[2] - mid[2], cx = o[0] - mid[0], cy = o[1] - mid[1], cz = o[2] - mid[2];
    const float r1 = root(fma1(az, az, fma1(ax, ax, ay * ay))) + b.v[6], r2 = root(fma1(cz, cz, fma1(cx, cx, cy * cy))) + o[6];
    const float r3 = root(fma1(size[2], size[2], fma1(size[0], size[0], size[1] * size[1]))), r = pick(r1 - r2, r1, r2);
    for (int i = 0; i < 3; i++) b.v[i] = mid[i], b.v[3 + i] = size[i];
    b.v[6] = pick(r3 - r, r, r3);
}

// A word of the light's or the object's fade, held to 0..1.
inline float held01(float v, float one, float zero)
{
    const float top = (double)v - (double)one >= 0.0 ? one : v;
    return (double)v - (double)zero >= 0.0 ? top : zero;
}
}  // namespace

template <class M> void d3_ObjectShadow(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], it = (uint32_t)ctx->gpr[4], cached = (uint32_t)ctx->gpr[5], whole_scene = (uint32_t)ctx->gpr[6];
    const uint32_t light = M::r32(it + 0xC), info = M::r32(it + 0x10);
    const uint32_t lists = M::r32(self + 0x64) + M::r32(light + 0x118) * 36;
    if (M::r32(info + 0xC8)) return;
    const int32_t views = (int32_t)M::r32(self + 0x5C);
    if (views > 2) {
        D3_LIFTED(M, ctx, 00771D88);
        return;
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x3A0;
    const uint32_t f = (uint32_t)frame;
    ctx->gpr[1] = frame;

    // What the views see of it.
    const uint32_t index = M::r32(info + 0x1C);
    bool opaque = false, kept = false, always = false, lit = false, seen = false;
    for (int32_t v = 0; v < views; v++) {
        const uint32_t view = M::r32(self + 0x58) + v * 4256;
        uint32_t rel = M::r32(M::r32(view + 0x560) + index * 4);
        if (!(rel >> 5 & 1)) {
            const uint32_t proxy = M::r32(info + 4);
            ctx->gpr[3] = frame + 0x1C4, ctx->gpr[4] = proxy, ctx->gpr[5] = view;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(proxy) + 0x2C)));
            rel = M::r32(f + 0x1C4);
        }
        // Is it hidden? The answer changes nothing here, but asking can wait for the graphics.
        if (!(M::r32(view + 0xF38) >> 27 & 1) && M::r32(view + 4)) {
            ctx->gpr[3] = M::r32(view + 4), ctx->gpr[4] = M::r32(info + 8), ctx->gpr[5] = M::r32(light + 4), ctx->gpr[6] = (uint64_t)-1;
            D3_CALL(M, ctx, 006B4E60);
        }
        opaque |= (rel >> 31 | rel >> 30 | rel >> 28) & 1;
        kept |= rel >> 19 & 1;
        always |= rel >> 23 & 1;
        lit |= rel >> 21 & 1;
        const uint32_t bits = M::r32(view + 0x538);
        seen |= M::r32((bits ? bits : view + 1320) + (uint32_t)((int32_t)index / 32) * 4) >> (index & 31) & 1;
    }
    if (!opaque) {
        ctx->gpr[1] = sp;
        return;
    }
    M::w32(f + 0x1EC, 0), M::w32(f + 0x1F0, 0), M::w32(f + 0x1F4, 0);
    attached<M>(ctx, M::r32(self), info, false, f + 0x1EC);
    const int32_t things = (int32_t)M::r32(f + 0x1F0);
    Bounds b;
    for (int i = 0; i < 7; i++) b.v[i] = d3_rf<M>(info + 0x3C + i * 4);
    for (int32_t i = 0; i < things; i++) unite<M>(b, M::r32(M::r32(f + 0x1EC) + i * 4) + 60);
    for (int i = 0; i < 7; i++) d3_wf<M>(f + 0x220 + i * 4, b.v[i]);

    // Its size on the screen, the size of the shadow, how far it is faded.
    int32_t smallest = (int32_t)M::r32(light + 0x15C), largest = (int32_t)M::r32(light + 0x160);
    const int32_t want = (int32_t)M::r32(0x01A1311C);
    if (smallest <= 0) smallest = (int32_t)M::r32(0x01A13114);
    if (largest <= 0) largest = want;
    const uint32_t wide = (uint32_t)held(want, (int32_t)M::r32(0x01991258)) - 10, high = (uint32_t)held(want, (int32_t)M::r32(0x0199125C)) - 10;
    const uint32_t cap = least((uint32_t)largest - 10, wide), cap_high = least((uint32_t)largest - 10, high);
    int32_t all = (int32_t)M::r32(light + 0x164);
    if (all <= 0) all = (int32_t)M::r32(0x01A13174);
    const float zero = d3_rf<M>(0x00771D68), one = d3_rf<M>(0x00771D6C), half = d3_rf<M>(0x00771D70);
    const uint32_t object = M::r32(info + 0x34);
    float closest = zero, strongest = zero, strongest2 = zero, alpha[2] = { zero, zero }, alpha2[2] = { zero, zero };
    uint32_t chosen = 0;
    for (int32_t v = 0; v < views; v++) {
        const uint32_t view = M::r32(self + 0x58) + v * 4256;
        const float w = fma1(b.v[2], d3_rf<M>(view + 0x29C), fma1(b.v[0], d3_rf<M>(view + 0x27C), b.v[1] * d3_rf<M>(view + 0x28C))) + d3_rf<M>(view + 0x2AC);
        const float p0 = d3_rf<M>(view + 0xA0), p1 = d3_rf<M>(view + 0xB4), h0 = p0 * half, h1 = p1 * half, deep = pick(w - one, w, one);
        const float s0 = d3_rf<M>(view + 0x40) * half * p0, s1 = d3_rf<M>(view + 0x44) * half * p1;
        const float closeness = pick(h0 - h1, h0, h1) * b.v[6] / deep, on_screen = pick(s0 - s1, s0, s1) * b.v[6] / deep;
        closest = pick(closest - closeness, closest, closeness);
        const int32_t size = whole((double)(on_screen * d3_rf<M>(0x01A13124)));
        const uint32_t lowest = least(wide, (uint32_t)smallest);
        chosen = most(chosen, lowest > (uint32_t)size ? lowest : least(cap, (uint32_t)size));
        alpha[v] = alpha2[v] = one;
        if (object >> 9 & 1) {
            alpha[v] = faded<M>(ctx, size, smallest, all, one, zero);
            const int32_t size2 = whole((double)((float)(double)(uint32_t)size * d3_rf<M>(0x01A13128)));
            alpha2[v] = faded<M>(ctx, size2, (int32_t)M::r32(0x01A13118), (int32_t)M::r32(0x01A13178), one, zero);
        }
        strongest = pick(strongest - alpha[v], strongest, alpha[v]);
        strongest2 = pick(strongest2 - alpha2[v], strongest2, alpha2[v]);
    }
    const uint32_t n = views > 0 ? (uint32_t)views : 0;
    for (uint32_t a = 0x1F8; a <= 0x20C; a += 0x14) M::w32(f + a + 8, 0), M::w32(f + a + 12, n), M::w32(f + a + 16, n ? 2 : 0);

    // Is there a shadow on what does not move, too?
    bool still = false;
    if ((M::r32(light + 0x144) >> 23 & 1) && !M::r32(0x019BD78C) && (object >> 23 & 1) && seen)
        still = !dominant(M::r8(light + 0x158)) || ((object >> 19 & 1) && (object >> 27 & 1));
    Bounds wider = b;
    if (still && M::r32(0x0199BE94)) {
        const float s = d3_rf<M>(0x0199BE98), more = s + one, xs = b.v[3] * s, ys = b.v[4] * s, zs = b.v[5] * s;
        for (int i = 3; i < 6; i++) wider.v[i] = b.v[i] * more;
        wider.v[6] = b.v[6] + root(fma1(zs, zs, fma1(xs, xs, ys * ys)));
    }
    for (int i = 0; i < 7; i++) d3_wf<M>(f + 0x23C + i * 4, wider.v[i]);

    const float weak = d3_rf<M>(0x00771D74);
    bool made = strongest > weak || (still && strongest2 > weak);
    if (made) {
        ctx->gpr[3] = light, ctx->gpr[4] = frame + 0x23C, ctx->gpr[5] = frame + 0x90;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(light) + 0x4C)));
        made = (uint32_t)ctx->gpr[3] != 0;
    }
    if (!made) {
        ctx->gpr[1] = sp;
        return;
    }

    // Objects that came into view, or went out of it, fade in or out when the light says so.
    float fade = one;
    const float over = d3_rf<M>(light + 0x184), now = d3_rf<M>(self + 0x30);
    const float since = now - d3_rf<M>(info + 0xD0), gone = now - d3_rf<M>(info + 0xD4);
    double tiny;
    const uint64_t bits = M::r64(0x00771D78);
    memcpy(&tiny, &bits, 8);
    if (!((double)over <= tiny)) {
        const float most_sharp = d3_rf<M>(0x00771D80), curve = d3_rf<M>(light + 0x188), e = pick(most_sharp - curve, most_sharp, curve);
        if (seen) {
            const float was = d3_rf<M>(it + 4);
            fade = held01(fma1(power<M>(ctx, pick(over - gone, gone, over) / over, one / e), one - was, was), one, zero);
            d3_wf<M>(it, fade);
        } else {
            const float q = power<M>(ctx, pick(over - since, since, over) / over, e), was = d3_rf<M>(it);
            fade = held01((float)-__builtin_fma((double)was, (double)q, -(double)was), one, zero);
            d3_wf<M>(it + 4, fade);
        }
    }

    const auto shadow = [&](uint32_t p, bool second, uint32_t wide_, uint32_t high_) {      // 0076A378, its constructor
        ctx->gpr[3] = p, ctx->gpr[4] = light, ctx->gpr[5] = info, ctx->gpr[6] = it, ctx->gpr[7] = frame + 0x90;
        ctx->gpr[8] = second, ctx->gpr[9] = wide_, ctx->gpr[10] = high_, ctx->fpr[1] = closest;
        M::w64(f + 0x78, frame + (second ? 524 : 504));
        D3_CALL(M, ctx, 0076A378);
    };
    for (uint32_t v = 0; v < n; v++) d3_wf<M>(f + 0x1F8 + v * 4, alpha[v] * fade);
    if (lit && fade * strongest > weak && (!dominant(M::r8(light + 0x158)) || (M::r32(light + 0x144) >> 29 & 1))) {
        const uint32_t w_ = chosen < cap ? half_power(chosen) : cap;
        const uint32_t narrow = (uint32_t)whole((double)((float)(double)chosen / d3_rf<M>(f + 0x1A8)));
        const uint32_t h_ = narrow < cap_high ? half_power(narrow) : cap_high;
        const uint32_t p = stack_bytes<M>(ctx, 1344, 16);
        if (p) shadow(p, false, w_, h_);
        push<M>(ctx, lists + 12, p);
        push<M>(ctx, lists, p);
        for (int32_t i = 0; i < things; i++) {
            ctx->gpr[3] = p, ctx->gpr[4] = M::r32(M::r32(f + 0x1EC) + i * 4), ctx->gpr[5] = (uint64_t)self + 88;
            D3_CALL(M, ctx, 0076DE50);
        }
        ctx->gpr[3] = p, ctx->gpr[4] = M::r32(it + 0x10), ctx->gpr[5] = (uint64_t)self + 88;
        D3_CALL(M, ctx, 0076DE50);
    }
    for (uint32_t v = 0; v < n; v++) d3_wf<M>(f + 0x20C + v * 4, alpha2[v] * fade);
    if (!(fade * strongest2 > weak) || !still || (!lit && !kept)) {
        ctx->gpr[1] = sp;
        return;
    }

    // Not when a shadow of the whole scene has it already, near enough to be sharp there.
    if (lit && !always) {
        const float x = wider.v[0], y = wider.v[1], z = wider.v[2], r = wider.v[6];
        for (int32_t i = 0; i < (int32_t)M::r32(whole_scene + 4); i++) {
            const uint32_t other = M::r32(M::r32(whole_scene) + i * 4), of = M::r32(other + 8);
            ctx->gpr[3] = of, ctx->gpr[4] = frame + 484;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(of) + 0x68)));
            const uint32_t view = M::r32(other + 0x58);
            const float dx = d3_rf<M>(other + 0x4A4) - x, dy = d3_rf<M>(other + 0x4A8) - y, dz = d3_rf<M>(other + 0x4AC) - z;
            const float vx = d3_rf<M>(view + 0x370) - x, vy = d3_rf<M>(view + 0x374) - y, vz = d3_rf<M>(view + 0x378) - z;
            float room = d3_rf<M>(other + 0x4B0) - r, reach = d3_rf<M>(f + 484) - d3_rf<M>(0x00771D84) - r;
            room = pick(room, room, zero), reach = pick(reach, reach, zero);
            if (fma1(dz, dz, fma1(dx, dx, dy * dy)) >= room * room || fma1(vz, vz, fma1(vx, vx, vy * vy)) >= reach * reach) continue;
            if (kept) break;
            ctx->gpr[1] = sp;
            return;
        }
    }

    // The shadow on what does not move: the one kept from an earlier frame, or a new one.
    const float factor = d3_rf<M>(0x01A13128), chosen_f = (float)(double)chosen;
    const uint32_t w_ = half_power((uint32_t)whole((double)(chosen_f * factor)));
    uint32_t h_ = half_power((uint32_t)whole((double)(chosen_f * factor / d3_rf<M>(f + 0x1A8))));
    h_ = least((uint32_t)whole((double)(factor * (float)(double)cap_high)), h_);
    ctx->gpr[3] = frame + 468, ctx->gpr[4] = self, ctx->gpr[5] = it, ctx->gpr[6] = frame + 0x90, ctx->gpr[7] = frame + 0x220, ctx->gpr[8] = w_, ctx->gpr[9] = h_;
    D3_CALL(M, ctx, 00771B00);
    uint32_t p = M::r32(f + 468);
    if (p) {
        ctx->gpr[3] = p + 1224, ctx->gpr[4] = frame + 524;
        D3_CALL(M, ctx, 0135FC28);
    } else {
        ctx->gpr[3] = 1344, ctx->gpr[4] = 8;
        D3_CALL(M, ctx, 000107DC);
        p = (uint32_t)ctx->gpr[3];
        if (p) {
            shadow(p, true, w_, h_);
            M::w32(f + 468, p);
            M::w32(p + 4, M::r32(p + 4) + 1);
        }
    }
    M::w32(f + 468, p);
    push<M>(ctx, lists + 12, p);
    ctx->gpr[3] = lists + 24, ctx->gpr[4] = frame + 468;
    D3_CALL(M, ctx, 0135FD8C);
    if (!(M::r32(p + 0x4E0) >> 28 & 1)) push<M>(ctx, cached, p);
    for (int32_t i = 0; i < things; i++) {
        ctx->gpr[3] = M::r32(f + 468), ctx->gpr[4] = M::r32(M::r32(f + 0x1EC) + i * 4);
        D3_CALL(M, ctx, 0076E67C);
    }
    ctx->gpr[3] = M::r32(f + 468), ctx->gpr[4] = M::r32(it + 0x10);
    D3_CALL(M, ctx, 0076E67C);
    if (p) {
        const uint32_t left = M::r32(p + 4) - 1;
        M::w32(p + 4, left);
        if (!left) {
            ctx->gpr[3] = p;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(p) + 4)));
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_ObjectShadow<MemDirect>(ppu_context*);
template void d3_ObjectShadow<MemOverlay>(ppu_context*);
