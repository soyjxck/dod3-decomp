/*
 * What is drawn into a shadow's depth buffer: the drawing policy of it (00765E78, 00766BD4, 007665C0, 00766430) and a mesh that
 * is drawn at once (00766EEC).
 *
 * The policy starts as mesh_policy.h has it: +18 vertex shader, +1C 0, +20 pixel shader or 0, +24 bits: 31 the shadow is of
 * something that does not move (its bit 25), 30 an argument, 29 the shadow's bit 26, 28 its bit 27, 27 fades, 26 the mesh's
 * bit 30, 25 depth of a point light at once.
 * The shadow: +08 light, +60 what is added to a place, +70 its matrix, +130 its depth, +4BC its size, +4DC +4E0 bits.
 */
#pragma once
#include "d3/depth_pass.h"
#include "d3/rasterizer.h"
#include "d3/shadow_gather.h"
#include "d3/v4.h"

namespace shadow_depth {
enum : uint32_t {
    kShadow = 0x0199BEF8,           /* the shadow being drawn */
    kZero = 0x00089B90,             /* 0, 1 */
};

/* Depth read by the graphics itself (and no colour written)? */
template <class M> inline bool by_hardware(bool no)
{
    if (!no && ((M::r32(0x01A13130) && M::r32(0x01A12AC4)) || M::r32(0x01A12ABC))) return true;
    return M::r32(0x01A12AB8) != 0;
}

/* What a material says of its shadow: does it cut holes (0xCC), is it lit through or fading in a way that needs its own
 * pixel shader (0xE4)? For the known class. */
template <class M> inline bool holes(uint32_t material, uint32_t owner)
{
    return M::r32(material + 0xA0) && M::r32(material + 0x9C) == 1 ? M::r32(material + 0xA4) != 0 : M::r32(owner + 0x628) >> 16 & 1;
}
template <class M> inline bool casts(uint32_t owner) { return mesh_policy::translucent(M::r8(owner + 0x3CC)) && (M::r32(owner + 0x624) >> 17 & 1); }

/* 00765E78. False: a material of a class not known; nothing is written. frame: its r1. */
template <class M>
inline bool make(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t factory, uint32_t proxy, uint32_t material, uint32_t still, uint32_t option,
                 uint32_t bit26, uint32_t bit27, uint32_t fades, bool force, uint32_t mesh_bit, uint32_t at_once)
{
    if (!mesh_policy::make<M>(policy, factory, proxy, material, false, force, d3_rf<M>(depth_pass::kBias), false)) return false;
    M::w32(policy, mesh_policy::kVtable);
    M::w32(policy + 0x1C, 0);
    const uint32_t bits = (M::r32(policy + 0x24) & 0x01FFFFFF) | still << 31 | (option & 1) << 30 | (bit26 & 1) << 29 | (bit27 & 1) << 28 |
                          (fades & 1) << 27 | (mesh_bit & 1) << 26 | (at_once & 1) << 25;
    M::w32(policy + 0x24, bits);
    const bool whole = (still || bit26) && !bit27 && !at_once;
    ctx->gpr[1] = frame;
    const uint32_t standard = material_lookup::material<M>(ctx, depth_pass::standard<M>(ctx, frame), frame);
    const uint32_t owner = M::r32(material + mesh_policy::kOwner);
    const bool own = holes<M>(material, owner) || casts<M>(owner);
    const bool hw = whole || (bits >> 25 & 1) ? false : by_hardware<M>(bits >> 30 & 1);
    const auto shader = [&](uint32_t m, uint32_t type) {
        return base_pass::shader<M>(ctx, frame, m, type, base_pass::virt<M>(ctx, frame, factory, 0x28));
    };
    M::w32(policy + 0x18, shader(own || depth_pass::moves<M>(material, owner) ? material : standard,
                                 bits >> 25 & 1 ? 0x01AEA3C8 : whole ? 0x01AEA1D0 : hw ? 0x01AEA278 : 0x01AEA320));
    uint32_t type, from = standard;
    if (own) from = material, type = whole ? 0x01AEA668 : bits >> 25 & 1 ? 0x01AEA7B8 : 0x01AEA518;
    else if (whole) type = fades ? 0x01AEA5C0 : 0x01AEA668;
    else if (fades) type = 0x01AEA470;
    else type = by_hardware<M>(option != 0) || (bits >> 25 & 1) ? 0 : 0x01AEA518;
    M::w32(policy + 0x20, type ? shader(from, type) : 0);
    return true;
}

/* 00766BD4: the policy's shaders and declaration, as 008B3D00 takes them, at `at`. */
template <class M> struct Bound {
    uint32_t v[3];
    inline Bound(uint32_t policy, uint32_t at)
    {
        const uint32_t ps = M::r32(policy + 0x20);
        v[0] = M::r32(M::r32(policy + 4) + 0x19C);
        v[1] = M::r32(M::r32(policy + 0x18) + 0x2C);
        v[2] = ps ? M::r32(ps + 0x30) : 0;
        for (uint32_t i = 0; i < 3; i++) {
            M::w32(at + 4 * i, v[i]);
            base_pass::hold<M>(v[i]);
        }
    }
    inline void let_go(ppu_context* ctx)
    {
        for (uint32_t i = 3; i-- > 0;) base_pass::let_go<M>(ctx, v[i]);
    }
};

/* 0016AD80: is a light of this kind's shadow read by the graphics itself? */
template <class M> inline bool light_by_hardware(uint32_t quality)
{
    if (M::r32(0x01A13130) && M::r32(0x01A12AC4)) return true;
    if (!quality && M::r32(0x01A1312C)) return true;
    return quality >= 3 && quality <= 5;
}

/* 00766430: the depth bias of a shadow. material_of(): the material the proxy draws with. */
template <class M, class Of> inline float bias(ppu_context* ctx, uint64_t frame, uint32_t shadow, Of&& material_of)
{
    enum : uint32_t { kConst = 0x00766420 };
    float b = d3_rf<M>(0x01A13148) * d3_rf<M>(kConst);
    const uint32_t w = M::r32(shadow + 0x4BC), h = M::r32(shadow + 0x4C0);
    const uint32_t first = M::r32(shadow + 0x4E0);
    b = b / (float)(double)(w < h ? h : w);
    if (!(first >> 26 & 1)) {
        const uint32_t material = material_of();
        if (M::r32(material) == mesh_policy::kMaterialVtable) b = b + d3_rf<M>(M::r32(material + mesh_policy::kOwner) + 0x390);
        else {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = material;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(material) + 0xDC)));
            b = b + (float)ctx->fpr[1];
        }
    }
    const bool hw = light_by_hardware<M>(M::r8(M::r32(shadow + 8) + 0x15A));
    const uint32_t flags = M::r32(shadow + 0x4E0);
    const int32_t cascade = (int32_t)M::r32(shadow + 0x4DC);
    if (hw) b = b + d3_rf<M>(kConst + 4);
    if (flags >> 25 & 1) b = d3_rf<M>(kConst + 8);
    if (flags >> 26 & 1) b = b * d3_rf<M>(kConst + 12);
    if (cascade > 0 && (flags >> 27 & 1)) b = (float)(double)cascade * d3_rf<M>(0x01A1315C) * b;
    return b;
}

/* 007665C0(policy, view, bound shader state): what the policy sets once. r1 as it is entered with. */
template <class M> inline void shared(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t state)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x170;
    const uint32_t f = (uint32_t)frame;
    const uint32_t vs = M::r32(policy + 0x18), proxy = M::r32(policy + 8), material = M::r32(policy + 0xC), shadow = M::r32(kShadow);
    depth_pass::factory_set<M>(ctx, frame, vs, M::r32(policy + 4), view);
    const uint32_t flags = M::r32(shadow + 0x4E0);
    const bool still = flags >> 25 & 1;
    const auto context = [&](uint32_t at, uint32_t p, uint32_t m) {         /* (the clock stands still for such a shadow) */
        M::w32(at, p);
        M::w32(at + 4, m);
        M::w32(at + 8, still ? M::r32(kZero) : M::r32(M::r32(view) + 0x28));
        M::w32(at + 12, still ? M::r32(kZero) : M::r32(M::r32(view) + 0x30));
        M::w32(at + 16, view);
        M::w32(at + 20, !still || !M::r32(0x0199BE94));
        M::w32(at + 24, 0);
    };
    context(f + 0xF4, proxy, material);
    ctx->gpr[1] = frame;
    if (M::r32(f + 0x108)) depth_pass::vertex_values<M>(ctx, frame - 0x90, vs, material, proxy, f + 0xF4);
    else {
        ctx->gpr[3] = vs + 0x6C;
        ctx->gpr[4] = vs;
        ctx->gpr[5] = f + 0xF4;
        D3_CALL(M, ctx, 00605DD8);
    }
    const uint32_t vertex = M::r32(vs + 0x2C);

    const V4 k = v4_ld<M>(0x01A57100), r0 = v4_ld<M>(shadow + 112), r1 = v4_ld<M>(shadow + 128), r2 = v4_ld<M>(shadow + 144), r3 = v4_ld<M>(shadow + 160);
    const V4 one = v4_splat(d3_rf<M>(kZero + 4)), none = {};
    const V4 dx = v4_splat(d3_rf<M>(shadow + 96)) - v4_splat(d3_rf<M>(view + 592));
    const V4 dy = v4_splat(d3_rf<M>(shadow + 100)) - v4_splat(d3_rf<M>(view + 596));
    const V4 dz = v4_splat(d3_rf<M>(shadow + 104)) - v4_splat(d3_rf<M>(view + 600));
    const V4 nothing = v4_madd(none, r0, k);
    const V4 a = v4_madd(none, r3, v4_madd(none, r2, v4_madd(none, r1, v4_madd(one, r0, k))));
    const V4 b = v4_madd(none, r3, v4_madd(none, r2, v4_madd(one, r1, nothing)));
    const V4 c = v4_madd(none, r3, v4_madd(one, r2, v4_madd(none, r1, nothing)));
    const V4 d = v4_madd(one, r3, v4_madd(dz, r2, v4_madd(dy, r1, v4_madd(dx, r0, k))));
    v4_st<M>(f + 0x70, v4_fix(a));
    v4_st<M>(f + 0x80, v4_fix(b));
    v4_st<M>(f + 0x90, v4_fix(c));
    v4_st<M>(f + 0xA0, v4_fix(d));
    vparam::set<M>(ctx, frame, vertex, vs + 0xD0, 64, f + 0x70);

    d3_wf<M>(f + 0xB8, d3_rf<M>(kZero + 4) / d3_rf<M>(shadow + 0x130));
    vparam::set<M>(ctx, frame, vertex, vs + 0xD4, 4, f + 0xB8);
    const auto bias_of = [&](uint32_t p) {
        return bias<M>(ctx, frame - 0xA0, shadow, [&] { return material_lookup::material<M>(ctx, p, frame - 0xA0); });
    };
    d3_wf<M>(f + 0xC0, bias_of(proxy));
    vparam::set<M>(ctx, frame, vertex, vs + 0xD8, 4, f + 0xC0);
    const uint32_t now = M::r32(shadow + 0x4E0);
    d3_wf<M>(f + 0xBC, (now >> 25 & 3) && (now >> 27 & 1) ? 1.0f : 0.0f);
    vparam::set<M>(ctx, frame, vertex, vs + 0xDC, 4, f + 0xBC);

    if (const uint32_t ps = M::r32(policy + 0x20)) {
        context(f + 0xD8, M::r32(policy + 8), M::r32(policy + 0xC));
        ctx->gpr[1] = frame;
        if (__builtin_expect(!base_pass::pixel_values<M>(ctx, ps + 0x64, ps, f + 0xD8, 0), 0)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = ps + 0x64;
            ctx->gpr[4] = ps;
            ctx->gpr[5] = f + 0xD8;
            ctx->gpr[6] = 0;
            D3_CALL(M, ctx, 00605AC8);
        }
        bool mark = false;
        if (M::r16(ps + 0x126)) {
            const uint32_t v = pxc::bits(d3_rf<M>(kZero + 4) / d3_rf<M>(shadow + 0x130));
            mark = pxc::set<M>(ps + 0x124, 4, &v);
        }
        const uint32_t v = pxc::bits(bias_of(M::r32(policy + 8)));
        mark |= pxc::set<M>(ps + 0x128, 4, &v);
        if (mark) pxc::mark<M>();
    }
    base_pass::streams<M>(ctx, frame - 0x80, M::r32(policy + 4));
    ctx->gpr[1] = frame;
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 008B3D00);
    uint32_t cull = 0;
    if (!(M::r32(policy + 0x10) >> 31)) {
        const uint32_t bits = M::r32(policy + 0x24);
        cull = ((bits >> 26 ^ bits >> 25) & 1) != (uint32_t)(M::r32(view + 0x4C4) != 0) ? 2 : 1;
    }
    const uint32_t zero = M::r32(kZero);
    if (__builtin_expect(!rasterizer::set<M>(2, cull, d3_rf<M>(policy + 0x14), zero), 0)) {
        M::w32(f + 0xC4, 2);
        M::w32(f + 0xC8, cull);
        M::w32(f + 0xCC, M::r32(policy + 0x14));
        M::w32(f + 0xD0, zero);
        M::w32(f + 0xD4, 1);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = f + 0xC4;
        D3_CALL(M, ctx, 008B5718);
    }
    ctx->gpr[1] = sp;
}

/* 006058F8 and the rest for one element of a mesh, and its draw (00767360 to 007673F0). */
template <class M> inline void element(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t mesh, uint32_t mesh_at, uint64_t index, uint64_t info, uint32_t view, uint64_t back)
{
    const uint32_t vs = M::r32(policy + 0x18), inner = (uint32_t)frame - 0xB0;
    ctx->gpr[1] = frame;
    base_pass::factory_mesh<M>(ctx, vs, mesh, (uint32_t)index, view);
    M::w32(inner + 0x70, M::r32(vs + 0x2C));
    ctx->gpr[1] = inner;
    if (!mesh_vertex::set<M>(ctx, vs + 0x6C, inner + 0x70, (uint32_t)info, mesh, (uint32_t)index, view)) {
        ctx->gpr[1] = inner;
        ctx->gpr[3] = vs + 0x6C;
        ctx->gpr[4] = inner + 0x70;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        D3_CALL(M, ctx, 01216C28);
    }
    mesh_light::screen_size<M>(ctx, inner - 0xC0, vs + 0xA4, vs, view + 372);
    if (const uint32_t ps = M::r32(policy + 0x20)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = ps + 0x64;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        ctx->gpr[9] = back;
        D3_CALL(M, ctx, 00604FA8);
    }
    depth_pass::draw_element<M>(ctx, frame, policy, mesh_at, index);
}

/* 00766EEC(view, { the shadow, option }, mesh, back faces?, -, scene info). r1 as it is entered with. Answers whether it was
 * drawn; -1: the lifted body has to do it, nothing is done yet. */
template <class M> inline int draw(ppu_context* ctx, uint32_t view, uint32_t shadow, uint32_t option, uint32_t mesh, uint64_t back, uint64_t info_)
{
    if (!(M::r32(mesh + 0xD8) >> 28 & 1)) return 0;
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x120;
    const uint32_t f = (uint32_t)frame, info = (uint32_t)info_;
    uint32_t proxy = M::r32(mesh + 0xF4);
    uint32_t material = material_lookup::material<M>(ctx, proxy, frame);
    if (M::r32(material) != mesh_policy::kMaterialVtable) return -1;
    const uint32_t owner = M::r32(material + mesh_policy::kOwner);
    const uint32_t blend = M::r32(material + 0xA0) ? M::r32(material + 0x9C) : M::r8(owner + 0x3CC);
    if ((mesh_policy::translucent(blend) || blend == 8) && !casts<M>(owner)) return 0;
    uint32_t fades = 0;
    if (!holes<M>(material, owner) && !(M::r32(owner + 0x624) >> 28 & 1) && !casts<M>(owner) && !depth_pass::moves<M>(material, owner)) {
        const uint32_t state = M::r32(view + 4);
        fades = state && info && depth_pass::fading<M>(state, info);
        proxy = depth_pass::standard<M>(ctx, frame);
        material = material_lookup::material<M>(ctx, proxy, frame);
        if (M::r32(material) != mesh_policy::kMaterialVtable) return -1;
    }
    const uint32_t policy = f + 0x9C, flags = M::r32(shadow + 0x4E0);
    M::w32(policy + 0x10, 0);       /* (bits are set in what was there) */
    M::w32(policy + 0x24, 0);
    uint32_t at_once = 0;
    if (M::r32(0x0199BE8C) && M::r32(0x01A12C50) == 4 && (flags >> 26 & 1)) {
        const uint32_t type = M::r8(M::r32(shadow + 8) + 0x158);
        at_once = type == 4 || type == 5;
    }
    ctx->gpr[1] = frame;
    make<M>(ctx, frame - 0xC0, policy, M::r32(mesh + 0xF0), proxy, material, flags >> 25 & 1, option, flags >> 26 & 1, flags >> 27 & 1, fades,
            M::r32(info + 0x34) >> 24 & 1, M::r32(mesh + 0xD8) >> 30 & 1, at_once);
    ctx->gpr[1] = frame;
    Bound<M> bound(policy, f + 0x90);
    shared<M>(ctx, policy, view, frame + 0x90);
    ctx->gpr[1] = frame;
    bound.let_go(ctx);
    for (int32_t i = 0; i < (int32_t)M::r32(mesh + 0xC0); i++)
        element<M>(ctx, frame, policy, mesh, mesh, (uint64_t)(int64_t)i, info_, view, back);
    ctx->gpr[1] = sp;
    return 1;
}
}  // namespace shadow_depth
