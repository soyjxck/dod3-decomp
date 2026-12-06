/*
 * The base pass of meshes that move (012CAC58 with 0128B440): which light a mesh gets, the drawing policy for it, and its draw.
 *
 * Told here: no light (012831C0), the sky light with light from all sides (01285FA8, in draw_list.h), the sky light alone
 * (01285410 with 01228660), one direction with light from all sides (01284810 with 01222DD8). The functions between (012839F8,
 * 012868A0, 01285D00, 01285168) choose by the fog, and all they choose from is the same.
 *
 * The mesh { mesh, material, scene info or 0, blend mode, lighting model (2: none), fog? }, the draw { view, back faces?, -, - }.
 * The scene info: +34 bits, +B8 its light, +BC its light from all sides.
 */
#pragma once
#include "d3/draw_list.h"

namespace moving_mesh {
/* 01285410, 01228660: the sky light's colour. The element: two words, bit 31 and 30 and a shadow. */
struct Sky {
    enum : uint32_t {
        kVertex = 112, kFog = 212, kScreen = 168,
        kPixel = 164, kColour = 0x16C, kTwoSided = 0x164,
        kMode = 0x28, kBits = 0x2C, kColours = 0x2C, kFrame = 0x100, kStreams = 0,
        kOff = 0x001B3914, kOn = 0x001B3910,
        kDraw = 0x1B0, kPolicy = 0xC8, kBound = 0x84, kLast = 312,          /* the draw's frame: the policy, the shaders, for 00604D48 */
        kLink = 100, kElement = 20, kMesh = 0xC, kState = 72,               /* in a static draw list (012A14BC) */
        kVertexType = 0x01AE54A0, kPixelTypeColour = 0x01AE5890, kPixelType = 0x01AE57E8,
    };
    template <class M> static void light(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view, uint32_t info, uint32_t, uint32_t pp, uint32_t, uint32_t ps, uint32_t element)
    {
        mesh_light::sky_light<M>(ctx, (uint32_t)frame - 0xB0, policy + 32, view, info, pp, ps, element);
    }
    template <class M> static void shared(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view) { draw_list::SkyLight::shared<M>(ctx, frame, policy, view); }
};

/* 01284810, 01222DD8: a light from one direction and from all sides. The element: 144 bytes of the latter, then bits, a shadow
 * and the light. */
struct Sides {
    enum : uint32_t {
        kVertex = 112, kFog = 212, kScreen = 168,
        kPixel = 136, kColour = 0x150, kTwoSided = 0x148,
        kMode = 0x24, kBits = 0x28, kColours = 0x28, kFrame = 0x100, kStreams = 1,
        kOff = 0x00089B90, kOn = 0x00089B94,
        kDraw = 0x250, kPolicy = 0x16C, kBound = 0x134, kLast = 472,
        kVertexType = 0x01AE5DD0, kPixelTypeColour = 0x01AE61C0, kPixelType = 0x01AE6118,
    };
    /* 00339C9C: 002218D8, then 002683E0 */
    template <class M> static void light(ppu_context* ctx, uint64_t frame, uint32_t, uint32_t view, uint32_t info, uint32_t vp, uint32_t pp, uint32_t vs, uint32_t ps, uint32_t element)
    {
        const uint64_t outer = frame - 0xA0, inner = outer - 0x120;
        const uint32_t s = (uint32_t)inner, light = M::r32(element + 144 + 8);
        bool mark = false;
        if (light) {
            const float v[4] = { -d3_rf<M>(light + 0x38), -d3_rf<M>(light + 0x48), -d3_rf<M>(light + 0x58), 0.0f };
            mesh_light::vertex<M>(ctx, s, s + 0x70, vs, vp, v);
            if (pp) {
                ctx->gpr[1] = inner;
                ctx->gpr[3] = s + 0xB0;
                ctx->gpr[4] = light;
                ctx->gpr[5] = info + 60u;
                d3_icall<M>(ctx, M::r32(M::r32(M::r32(light) + 4)));
                const float r = d3_rf<M>(s + 0xB0), g = d3_rf<M>(s + 0xB4), b = d3_rf<M>(s + 0xB8);
                const uint8_t type = M::r8(light + 0x158);
                const float scale = type == 3 || type == 5 || type == 7 ? d3_rf<M>(info + 0xC0) : d3_rf<M>(0x0008C3F0);
                const float c[4] = { r * scale, g * scale, b * scale, 0.0f };
                mesh_light::pixel<M>(pp, 16, c);
                const uint32_t flags = M::r32(element + 144), shadow = M::r32(element + 148);
                if (draw_list::flag4<M>(pp + 4, flags >> 31)) pxc::mark<M>();
                if (shadow || (flags >> 30 & 1)) {          /* (006B2DD0 does nothing with neither) */
                    ctx->gpr[1] = inner;
                    ctx->gpr[3] = pp + 4;
                    ctx->gpr[4] = view;
                    ctx->gpr[5] = ps;
                    ctx->gpr[6] = flags >> 30 & 1;
                    ctx->gpr[7] = shadow;
                    D3_CALL(M, ctx, 006B2DD0);
                }
            }
        } else {
            const float v[4] = { 0.0f, 0.0f, 1.0f, 0.0f }, c[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            mesh_light::vertex<M>(ctx, s, s + 0x90, vs, vp, v);
            if (pp) {
                mesh_light::pixel<M>(pp, 16, c);
                if (draw_list::flag4<M>(pp + 4, false)) pxc::mark<M>();
            }
        }
        if (!pp) return;
        const uint32_t n = M::r16(pp + 26);
        if (!n) return;
        if (n > 112) {
            ctx->gpr[1] = outer;
            ctx->gpr[3] = ps;
            ctx->gpr[4] = element;
            ctx->gpr[5] = pp + 24;
            D3_CALL(M, ctx, 002683E0);
            return;
        }
        uint32_t v[28];
        for (uint32_t k = 0; k < 3; k++) {
            v[k] = M::r32(element + k * 0x30);
            for (uint32_t j = 0; j < 8; j++) v[4 + k * 8 + j] = M::r32(element + k * 0x30 + 4 + j * 4);
        }
        v[3] = 0;
        pxc::put<M>(M::r16(pp + 24), n, 112, v);
        pxc::mark<M>();
    }
    template <class M> static void shared(ppu_context*, uint64_t, uint32_t, uint32_t) {}
};

/* What all of them start with: the policy at `policy`, its shaders, and those bound at `at`. r1 as it is entered with. */
template <class M>
inline void policy_of(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t mesh, uint32_t material)
{
    const uint32_t factory = M::r32(mesh + 0xF0), proxy = M::r32(mesh + 0xF4);
    const float bias = d3_rf<M>(base_pass::kNear + 4);
    M::w32(policy + 0x10, 0);       /* (bits are set in what was there) */
    M::w32(policy + 0x24, 0);
    M::w32(policy + 0x28, 0);
    M::w32(policy + 0x2C, 0);
    if (!mesh_policy::make<M>(policy, factory, proxy, material, false, false, bias, false)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy;
        ctx->gpr[4] = factory;
        ctx->gpr[5] = proxy;
        ctx->gpr[6] = material;
        ctx->gpr[7] = ctx->gpr[8] = ctx->gpr[10] = 0;
        ctx->fpr[1] = bias;
        D3_CALL(M, ctx, 00605E5C);
    }
    M::w32(policy, mesh_policy::kVtable);
}
template <class M> inline void shaders(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t material, uint32_t vertex, uint32_t pixel, uint32_t at, uint32_t* bound)
{
    const uint32_t factory = M::r32(policy + 4), type = base_pass::virt<M>(ctx, frame, factory, 0x28);
    const uint32_t vs = base_pass::shader<M>(ctx, frame, material, vertex, type);
    const uint32_t ps = base_pass::shader<M>(ctx, frame, material, pixel, type);
    M::w32(policy + 0x18, vs);
    M::w32(policy + 0x1C, ps);
    bound[0] = M::r32(factory + 0x19C), bound[1] = M::r32(vs + 0x2C), bound[2] = M::r32(ps + 0x30);
    for (uint32_t i = 0; i < 3; i++) {
        M::w32(at + 4 * i, bound[i]);
        base_pass::hold<M>(bound[i]);
    }
}
template <class M> inline bool colours(uint32_t x)
{
    const uint32_t info = M::r32(x + 8);
    return info && M::r32(x + 16) != 2 && base_pass::coloured<M>(info);
}

/* 01285410, 01284810(draw, mesh, the light's { light, bit 31 } or -, element). */
template <class M, class P> inline void draw(ppu_context* ctx, uint32_t d, uint32_t x, uint32_t light, uint32_t element)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - P::kDraw;
    const uint32_t f = (uint32_t)frame, policy = f + P::kPolicy;
    ctx->gpr[1] = frame;
    uint32_t mesh = M::r32(x), bound[3];
    const uint32_t material = M::r32(x + 4);
    const bool coloured = colours<M>(x);
    policy_of<M>(ctx, frame, policy, mesh, material);
    if constexpr (P::kMode == 0x28) {
        M::w32(policy + 0x20, M::r32(light));
        M::w32(policy + 0x24, (M::r32(policy + 0x24) & 0x7FFFFFFF) | (M::r32(light + 4) & 0x80000000));
    }
    M::w32(policy + P::kMode, M::r32(x + 12));
    M::w32(policy + P::kBits, (M::r32(policy + P::kBits) & 0x03FFFFFF) | (uint32_t)coloured << 31 | 0x40000000);
    shaders<M>(ctx, frame, policy, material, P::kVertexType, coloured ? P::kPixelTypeColour : P::kPixelType, f + P::kBound, bound);
    ctx->gpr[1] = frame;
    draw_list::set_shared<M, P>(ctx, policy, M::r32(d), f + P::kBound);
    ctx->gpr[1] = frame;
    for (uint32_t i = 3; i-- > 0;) base_pass::let_go<M>(ctx, bound[i]);
    for (uint32_t index = 0; mesh = M::r32(x), (int32_t)index < (int32_t)M::r32(mesh + 0xC0); index++)
        draw_list::draw_pass<M, P>(ctx, frame, policy, mesh, x, M::r32(x + 8), element, M::r32(d), index, M::r32(d + 4), f + P::kLast);
    ctx->gpr[1] = sp;
}

/* 012831C0(draw, mesh): no light. As 012187E8 (base_pass::draw_mesh), without its switches. */
template <class M> inline void draw_unlit(ppu_context* ctx, uint32_t d, uint32_t x)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x180;
    const uint32_t f = (uint32_t)frame, policy = f + 0xAC;
    ctx->gpr[1] = frame;
    uint32_t mesh = M::r32(x), bound[3];
    const uint32_t material = M::r32(x + 4);
    const bool coloured = colours<M>(x);
    policy_of<M>(ctx, frame, policy, mesh, material);
    M::w32(policy + 0x24, M::r32(x + 12));
    M::w32(policy + 0x28, (M::r32(policy + 0x28) & 0x03FFFFFF) | (uint32_t)coloured << 31 | 0x40000000);
    shaders<M>(ctx, frame, policy, material, base_pass::kVertexType, coloured ? base_pass::kPixelTypeColour : base_pass::kPixelType, f + 0x74, bound);
    ctx->gpr[1] = frame;
    base_pass::set_shared<M>(ctx, policy, M::r32(d), f + 0x74);
    ctx->gpr[1] = frame;
    for (uint32_t i = 3; i-- > 0;) base_pass::let_go<M>(ctx, bound[i]);
    for (uint32_t index = 0; mesh = M::r32(x), (int32_t)index < (int32_t)M::r32(mesh + 0xC0); index++) {
        const uint32_t view = M::r32(d), info = M::r32(x + 8), back = M::r32(d + 4), vs = M::r32(policy + 0x18);
        ctx->gpr[1] = frame;
        base_pass::factory_mesh<M>(ctx, vs, mesh, index, view);
        M::w32(f + 0x70, M::r32(vs + 0x2C));
        ctx->gpr[1] = frame;
        if (!mesh_vertex::set<M>(ctx, vs + 0x6C, f + 0x70, info, mesh, index, view)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = vs + 0x6C;
            ctx->gpr[4] = f + 0x70;
            ctx->gpr[5] = info;
            ctx->gpr[6] = mesh;
            ctx->gpr[7] = index;
            ctx->gpr[8] = view;
            D3_CALL(M, ctx, 01216C28);
        }
        mesh_light::screen_size<M>(ctx, f - 0xC0, vs + 0xA4, vs, view + 372);
        const uint32_t ps = M::r32(policy + 0x1C);
        if (M::r32(policy + 0x28) >> 31) {
            bool mark = pxc::set<M>(ps + 0x134, 16, info ? info + 0x98 : (uint32_t)base_pass::kColourBlack);
            mark |= pxc::set<M>(ps + 0x138, 16, info ? info + 0xA8 : (uint32_t)base_pass::kColourBlack);
            if (mark) pxc::mark<M>();
        }
        ctx->gpr[1] = frame;
        base_pass::factory_mesh<M>(ctx, ps, mesh, index, view);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = ps + 108;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        ctx->gpr[9] = back;
        D3_CALL(M, ctx, 00604FA8);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy;
        ctx->gpr[4] = view;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = back;
        ctx->gpr[9] = f + 280;
        D3_CALL(M, ctx, 00604D48);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy;
        ctx->gpr[4] = M::r32(x);
        ctx->gpr[5] = index;
        D3_CALL(M, ctx, 00604B20);
    }
    ctx->gpr[1] = sp;
}

/* How the view wants an object lit (bits of its proxy, +74): bits 15 to 17 in the views it names, else 18 to 20. */
template <class M> inline uint32_t wanted(uint32_t proxy, uint32_t view)
{
    const uint32_t how = M::r32(proxy + 0x74);
    if (how >> 22 & 1) {
        const uint32_t n = M::r32(proxy + 0x7C), list = M::r32(proxy + 0x78), name = M::r32(view + 0x14);
        for (uint32_t p = list; p < list + (n << 2); p += 4)
            if (M::r32(p) == name) return how >> 15 & 7;
    }
    return how >> 18 & 7;
}

/* 0128B440(mesh, draw). False: something rarer (a light map, a class of material not known ...); nothing is done yet. r1 as it
 * is entered with. */
template <class M> inline bool lit(ppu_context* ctx, uint32_t x, uint32_t d)
{
    const uint32_t mesh = M::r32(x), kind = M::r32(x + 16), material = M::r32(x + 4), info = M::r32(x + 8);
    if ((kind != 2 && M::r32(mesh + 0xE0)) || M::r32(material) != mesh_policy::kMaterialVtable) return false;
    enum { kUnlit, kSkySides, kSky, kSides } how = kUnlit;
    const uint32_t flags = info ? M::r32(info + 0x34) : 0, bit = (flags >> 27 & 1) && (flags >> 19 & 1) ? 0x80000000u : 0;
    uint32_t light = 0, sides = 0;
    if (kind != 2 && info && !(M::r32(M::r32(material + mesh_policy::kOwner) + 0x628) >> 31) && (light = M::r32(info + 0xB8)) != 0) {
        const uint32_t type = M::r8(light + 0x158);
        sides = type == 3 || type == 5 || type == 7 || !(flags >> 12 & 1) ? M::r32(info + 0xBC) : 1;
        if (type == 3 || type == 5 || type == 7) how = sides ? kSkySides : kSky;
        else {
            if (!(flags >> 12 & 1) && (!sides || M::r32(0x01A13138) || wanted<M>(M::r32(info + 4), M::r32(d)) != 2)) return false;
            how = kSides;
        }
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x3B0, inner = frame - 0xA0;
    const uint32_t f = (uint32_t)frame;
    ctx->gpr[1] = inner;
    const bool light_on = (M::r32(M::r32(M::r32(d)) + 0x18) | 1) & 2;
    if (how == kSides) {
        sides = M::r32(info + 0xBC);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = sides;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(sides) + 0xC)));
        const uint32_t from = (uint32_t)ctx->gpr[3], now = M::r32(x + 8);
        ctx->gpr[1] = inner;
        if (light_on) {
            M::move(f + 0x230, from & ~15u, 144);
            M::w32(f + 0x2C0, bit);
            M::w32(f + 0x2C4, 0);
            M::w32(f + 0x2C8, M::r32(now + 0xB8));
            draw<M, Sides>(ctx, d, x, 0, f + 0x230);
            ctx->gpr[1] = sp;
            return true;
        }
    }
    if (how == kUnlit || !light_on) {
        draw_unlit<M>(ctx, d, x);
        ctx->gpr[1] = sp;
        return true;
    }
    if (how == kSkySides) {
        M::w32(f + 0x2E0, light);
        M::w32(f + 0x2E4, 0);
        M::w32(f + 0x304, info);
        M::w32(f + 0x308, bit);
        M::w32(f + 0x30C, 0);
        draw_list::draw_sky_lit<M>(ctx, d, x, f + 0x2E0, f + 0x304);
    } else {
        M::w32(f + 0x2E8, light);
        M::w32(f + 0x2EC, 0);
        M::w32(f + 0x2F0, bit);
        M::w32(f + 0x2F4, 0);
        draw<M, Sky>(ctx, d, x, f + 0x2E8, f + 0x2F0);
    }
    ctx->gpr[1] = sp;
    return true;
}
}  // namespace moving_mesh
