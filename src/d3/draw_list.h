/*
 * UE3's static mesh draw lists: meshes by drawing policy, and which of them a
 * view sees. 012A1D94 (meshes with a light map and a shadow map) with
 * 012A1630 and 01250C50, 012A32D0 (with a light map) with 012A2B6C and
 * 01238CE0, 012A6B48 (another kind, without either) with 012A692C.
 *
 * A list: +00 the policies' order (indices), +04 how many, +0C the policies.
 * A policy's record: +00 for each mesh 8 bytes: a word of the view's bit map
 * and the bit in it; +0C the meshes, +10 how many, +18 the policy.
 * A policy: +04 vertex factory, +08 material proxy, +0C material, +10 bits (29:
 * drawn twice, back faces first; 28: without pixel parameters), +18 vertex
 * shader, +1C pixel shader, +20 the light map's policy; then the blend mode,
 * bits, and whether the sky light's two colours are set.
 */
#pragma once
#include "d3/base_pass_mesh.h"
#include "d3/mesh_light.h"
#include "d3/mesh_vertex_params.h"

namespace draw_list {
/* The frame's r1 and what the checks above it need, for a call of the game's. */
template <class M> inline uint32_t virt(ppu_context* ctx, uint64_t frame, uint32_t object, uint32_t slot)
{
    const uint32_t code = M::r32(M::r32(M::r32(object) + slot));
    if (code == 0x000C4800) return 0;           /* li r3,0 */
    ctx->gpr[1] = frame;
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}

/* Which of a view's three shadow channels a light has (00617B88), and whether it has more than fit (00628CF8).
 * channels: +00 how many fit, +04 the lights (8 bytes each), +08 how many, +10 the one light of its own or -1. */
template <class M> inline int32_t channel(uint32_t channels, int32_t light)
{
    const int32_t own = (int32_t)M::r32(channels + 16), n = (int32_t)M::r32(channels + 8), fit = (int32_t)M::r32(channels);
    if (own != -1 && light == own) return 0;
    const uint32_t list = M::r32(channels + 4);
    for (int32_t i = 0; i < n; i++) {
        if ((int32_t)M::r32(list + i * 8) != light) continue;
        int32_t over = (int32_t)((uint32_t)i - (uint32_t)fit);
        const int32_t last = (int32_t)((uint32_t)fit - 1);
        if (own == -1) return i < fit ? i : over > last ? last : over;
        if ((int32_t)((uint32_t)n + 1) <= fit) return i + 1;
        if (i < fit) return i;
        over = (int32_t)((uint32_t)over + 1);
        return over > last ? last : over;
    }
    return -1;
}
template <class M> inline bool beyond(uint32_t channels, int32_t light)
{
    const int32_t own = (int32_t)M::r32(channels + 16), n = (int32_t)M::r32(channels + 8), fit = (int32_t)M::r32(channels);
    if (own != -1 && light == own) return (int32_t)((uint32_t)n + 1) > fit;
    const uint32_t list = M::r32(channels + 4);
    for (int32_t i = 0; i < n; i++)
        if ((int32_t)M::r32(list + i * 8) == light) return i >= fit;
    return false;
}

/* A pixel shader parameter of four floats, all 1 or all 0: 008B4F50. Not marked. */
template <class M> inline bool flag4(uint32_t parameter, bool on)
{
    if (!M::r16(parameter + 2)) return false;
    const uint32_t to = pxc::kConstants + (M::r16(parameter) & ~15u), f = M::r32(0x00089B90 + (on ? 4 : 0));
    for (uint32_t i = 0; i < 4; i++) M::w32(to + i * 4, f);
    return true;
}

/* 00339D28: what the light of a policy (+00; +04 bit 31) sets for all its meshes: direction, colour, shadow. False: the
 * lifted body has to do it; nothing is done yet. frame: its r1 (its caller's less 120). */
template <class M>
inline bool light_shared(ppu_context* ctx, uint64_t frame, uint32_t self, uint32_t vparams, uint32_t pparams, uint32_t vs, uint32_t ps,
                         uint32_t factory, uint32_t view)
{
    enum : uint32_t { kGuard = 0x01AD87F0, kState = 0x01AD87EC, kFloats = 0x0008D210 };
    if (!pparams || !vparams || (M::r16(pparams + 0x22) && !M::r8(kGuard))) return false;
    const uint32_t f = (uint32_t)frame;
    if (factory) base_pass::streams<M>(ctx, frame - 0x80, factory);
    const uint32_t other = virt<M>(ctx, frame, M::r32(self), 0x60);
    uint32_t light = M::r32(self);
    if (M::r16(vparams + 2)) {
        if (other) {
            const float w = d3_rf<M>(other + 0x2C8);
            const float v[4] = { (d3_rf<M>(light + 0xA0) + d3_rf<M>(view + 0x250)) * w, (d3_rf<M>(light + 0xA4) + d3_rf<M>(view + 0x254)) * w,
                                 (d3_rf<M>(light + 0xA8) + d3_rf<M>(view + 0x258)) * w, w };
            mesh_light::vertex<M>(ctx, f, f + 0x80, vs, vparams, v);
        } else {
            const float v[4] = { -d3_rf<M>(light + 0x38), -d3_rf<M>(light + 0x48), -d3_rf<M>(light + 0x58), d3_rf<M>(kFloats) };
            mesh_light::vertex<M>(ctx, f, f + 0x80, vs, vparams, v);
        }
    }
    const uint32_t spot = virt<M>(ctx, frame, light, 0x64);
    bool mark = false;
    if (spot) {
        if (M::r16(pparams + 0xE)) {
            const uint32_t v[4] = { M::r32(spot + 0x38), M::r32(spot + 0x48), M::r32(spot + 0x58), 0 };
            mark |= pxc::set<M>(pparams + 0xC, 12, v);
        }
        if (M::r16(pparams + 0x12)) {
            const uint32_t v[4] = { M::r32(spot + 0xBF8), M::r32(spot + 0xBFC), 0, 0 };
            mark |= pxc::set<M>(pparams + 0x10, 16, v);
        }
        if (mark) pxc::mark<M>();       /* (a call may come before the next one) */
        mark = false;
    }
    bool shafts = false;
    if (((M::r32(M::r32(view) + 0x18) | 1) & 8) && M::r32(0x01A13108) && M::r32(0x01A1313C) &&
        ((M::r32(view + 0x524) >> 30 & 1) || !(M::r32(M::r32(self) + 0x144) >> 29 & 1))) {
        ctx->gpr[4] = f + 0xC0;
        shafts = virt<M>(ctx, frame, M::r32(self), 0x68) && !(M::r32(self + 4) >> 31) && M::r32(0x01A24C90);
    }
    mark |= flag4<M>(pparams + 0x14, shafts);
    if (shafts && M::r16(pparams + 0x1A)) {
        const uint32_t v[4] = { M::r32(f + 0xC0), M::r32(f + 0xC4), 0, 0 };
        mark |= pxc::set<M>(pparams + 0x18, 16, v);
    }
    mark |= flag4<M>(pparams, !other);
    mark |= flag4<M>(pparams + 4, spot != 0);
    if (mark) pxc::mark<M>();

    light = M::r32(self);
    const int32_t id = (int32_t)M::r32(light + 0x118);
    const uint32_t rhi = M::r32(ps + 0x30);
    if (M::r16(pparams + 0x22)) {
        uint32_t tex;
        if (M::r32(self + 4) >> 31) tex = M::r32(0x01A24AB8);
        else if (M::r32(0x01A24C8C)) tex = M::r32(0x01A247F0 + (beyond<M>(view + 0x50C, id) ? 23 * 16 : 22 * 16) + 296);
        else tex = M::r32(M::r32(0x01A1CBD0) + 20);
        fade_sampler::set<M>(ctx, frame, rhi, M::r16(pparams + 0x20), M::r32(kState), tex, d3_rf<M>(kFloats), d3_rf<M>(kFloats + 4),
                             d3_rf<M>(kFloats + 4), 0);
    }
    if (M::r16(pparams + 0x1E)) {
        const int32_t c = channel<M>(view + 0x50C, id);
        const uint32_t off = M::r32(kFloats), on = M::r32(kFloats + 8);
        const uint32_t v[4] = { c == 0 ? on : off, c == 1 ? on : off, c == 2 ? on : off, c == -1 ? on : off };
        if (pxc::set<M>(pparams + 0x1C, 16, v)) pxc::mark<M>();
    }
    return true;
}

/* A mesh's policy with a light map (012A32D0, 012A2B6C, 01238CE0). */
struct LightMap {
    enum : uint32_t {
        kLink = 96, kElement = 96, kMesh = 0x50, kState = 68,               /* record, mesh, where the mesh is, bound shaders */
        kVertex = 112, kFog = 212, kScreen = 168,                           /* in the vertex shader */
        kPixel = 116, kColour = 0x13C, kTwoSided = 0x134,                   /* in the pixel shader */
        kMode = 0x24, kBits = 0x28, kColours = 0x28, kFrame = 0x100,        /* in the policy; set_shared's frame */
        kStreams = 1,                                                       /* set_shared sets the vertex streams */
        kOff = 0x00089B90, kOn = 0x00089B94,
    };
    template <class M> static void light(ppu_context* ctx, uint64_t frame, uint32_t, uint32_t, uint32_t, uint32_t vp, uint32_t pp, uint32_t vs, uint32_t ps, uint32_t element)
    {
        mesh_light::light_map<M>(ctx, (uint32_t)frame - 0x110, vp, pp, vs, ps, element);
    }
    template <class M> static void shared(ppu_context*, uint64_t, uint32_t, uint32_t) {}
};
/* ... and a shadow map (012A1D94, 012A1630, 01250C50). */
struct ShadowMap {
    enum : uint32_t {
        kLink = 100, kElement = 160, kMesh = 0x90, kState = 72,
        kVertex = 120, kFog = 220, kScreen = 176,
        kPixel = 184, kColour = 0x180, kTwoSided = 0x178,
        kMode = 0x28, kBits = 0x2C, kColours = 0x2C, kFrame = 0x110, kStreams = 1,
        kOff = 0x001B3914, kOn = 0x001B3910,
    };
    template <class M> static void light(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view, uint32_t info, uint32_t vp, uint32_t pp, uint32_t vs, uint32_t ps, uint32_t element)
    {
        mesh_light::shadow_map<M>(ctx, (uint32_t)frame - 0x120, policy + 32, view, info, vp, pp, vs, ps, element);
    }
    template <class M> static void shared(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view)
    {
        const uint32_t vs = M::r32(policy + 0x18), ps = M::r32(policy + 0x1C);
        const uint32_t vp = vs ? vs + 112 : 0, pp = !(M::r32(policy + 0x10) >> 28 & 1) && ps ? ps + 116 : 0;
        if (light_shared<M>(ctx, frame - 0x120, policy + 32, vp, pp, vs, ps, 0, view)) return;
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy + 32;
        ctx->gpr[4] = vp;
        ctx->gpr[5] = pp;
        ctx->gpr[6] = vs;
        ctx->gpr[7] = ps;
        ctx->gpr[8] = 0;
        ctx->gpr[9] = M::r32(policy + 8);
        ctx->gpr[10] = view;
        D3_CALL(M, ctx, 00339D28);
    }
};

/* A moving mesh, lit by the sky light and by light from all sides (01285FA8, 0122DD00). Its "element" is three words: the
 * lights, then what the shadow map's policy has too. */
struct SkyLight {
    enum : uint32_t {
        kVertex = 112, kFog = 212, kScreen = 168,
        kPixel = 168, kColour = 0x170, kTwoSided = 0x168,
        kMode = 0x28, kBits = 0x2C, kColours = 0x2C, kFrame = 0x100, kStreams = 0,
        kOff = 0x001B3914, kOn = 0x001B3910,
    };
    /* 0033A4F4; 002683E0: nine numbers for each colour, turned round into seven rows of four */
    template <class M> static void light(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view, uint32_t info, uint32_t, uint32_t pp, uint32_t, uint32_t ps, uint32_t element)
    {
        mesh_light::sky_light<M>(ctx, (uint32_t)frame - 0xA0 - 0xB0, policy + 32, view, info, pp, ps, element + 4);
        if (!pp) return;
        const uint32_t sh = M::r32(M::r32(element) + 0xBC) + 720, n = M::r16(pp + 58);
        if (!n) return;
        if (n > 112) {
            ctx->gpr[1] = frame - 0xA0;
            ctx->gpr[3] = ps;
            ctx->gpr[4] = sh;
            ctx->gpr[5] = pp + 56;
            D3_CALL(M, ctx, 002683E0);
            return;
        }
        uint32_t v[28];
        for (uint32_t k = 0; k < 3; k++) {
            v[k] = M::r32(sh + k * 0x30);
            for (uint32_t j = 0; j < 8; j++) v[4 + k * 8 + j] = M::r32(sh + k * 0x30 + 4 + j * 4);
        }
        v[3] = 0;
        pxc::put<M>(M::r16(pp + 56), n, 112, v);
        pxc::mark<M>();
    }
    template <class M> static void shared(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t view)
    {
        const uint32_t vs = M::r32(policy + 0x18), ps = M::r32(policy + 0x1C), factory = M::r32(policy + 4);
        const uint32_t vp = vs ? vs + 108 : 0, pp = !(M::r32(policy + 0x10) >> 28 & 1) && ps ? ps + 108 : 0;
        if (light_shared<M>(ctx, frame - 0x120, policy + 32, vp, pp, vs, ps, factory, view)) return;
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy + 32;
        ctx->gpr[4] = vp;
        ctx->gpr[5] = pp;
        ctx->gpr[6] = vs;
        ctx->gpr[7] = ps;
        ctx->gpr[8] = factory;
        ctx->gpr[9] = M::r32(policy + 8);
        ctx->gpr[10] = view;
        D3_CALL(M, ctx, 00339D28);
    }
};

/* 01250C50, 01238CE0(policy, view, bound shaders): what all the policy's meshes share. r1 as they are entered with. */
template <class M, class P> inline void set_shared(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t state)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - P::kFrame;
    const uint32_t f = (uint32_t)frame;
    const uint32_t factory = M::r32(policy + 4), proxy = M::r32(policy + 8), material = M::r32(policy + 0xC);
    const uint32_t vs = M::r32(policy + 0x18), bits = M::r32(policy + P::kBits);
    ctx->gpr[1] = frame;

    base_pass::factory_set<M>(ctx, frame, vs, factory, view);
    base_pass::context<M>(f + 0x9C, proxy, material, view);
    const uint32_t vertex = M::r32(vs + 0x2C);
    if (__builtin_expect(!base_pass::vertex_values<M>(ctx, frame, vs + P::kVertex, M::r32(material + 0x68) + 252, f + 0x9C, proxy + 48), 0)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = vs + P::kVertex;
        ctx->gpr[4] = vertex;
        ctx->gpr[5] = M::r32(material + 0x68) + 252;
        ctx->gpr[6] = f + 0x9C;
        ctx->gpr[7] = proxy + 48;
        D3_CALL(M, ctx, 01217B98);
    }
    base_pass::fog<M>(ctx, frame, vs + P::kFog, factory, material, view, bits >> 26 & 1, vertex);

    const uint32_t ps = M::r32(policy + 0x1C);
    base_pass::factory_set<M>(ctx, frame, ps, factory, view);
    base_pass::context<M>(f + 0x80, proxy, material, view);
    ctx->gpr[1] = frame;
    if (__builtin_expect(!base_pass::pixel_values<M>(ctx, ps + P::kPixel, ps, f + 0x80, 0), 0)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = ps + P::kPixel;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = f + 0x80;
        ctx->gpr[6] = 0;
        D3_CALL(M, ctx, 00605AC8);
    }

    if (const uint32_t bytes = M::r16(ps + P::kTwoSided + 2)) {
        /* (a translucent material is asked for its lighting model too, and nothing is done with it) */
        if (mesh_policy::translucent(base_pass::blend_mode<M>(ctx, frame, material))) base_pass::lighting_model<M>(ctx, frame, material);
        const bool other = !((M::r32(M::r32(view) + 0x18) | 1) & 2);
        const uint32_t rgb = M::r32(other ? P::kOn : P::kOff), w = M::r32(other ? P::kOff : P::kOn);
        const uint32_t v[4] = { rgb, rgb, rgb, w };
        pxc::put<M>(M::r16(ps + P::kTwoSided), bytes, 16, v);
        pxc::mark<M>();
    }

    const uint32_t mode = M::r32(policy + P::kMode);
    uint32_t use = mode;
    if (mesh_policy::translucent(mode)) {
        const uint32_t m = base_pass::virt<M>(ctx, frame, M::r32(policy + 8), 0);
        bool zero;
        if (const uint32_t o = base_pass::owner<M>(m)) zero = (M::r32(o + 0x624) >> 20 & 1) && mesh_policy::translucent(M::r8(o + 0x3CC));
        else zero = base_pass::virt<M>(ctx, frame, m, 0x38) != 0;
        if (zero) use = 0;
    }
    if (use >= 1 && use <= 8) base_pass::blend_for<M>(ctx, frame, use, bits);
    else if (use != mode) base_pass::blend<M>(ctx, frame, 0x01AD8818, 0x0165BD34, 0x01AD8830);

    if (P::kStreams) base_pass::streams<M>(ctx, frame, factory);
    P::template shared<M>(ctx, frame, policy, view);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 008B3D00);
    ctx->gpr[1] = sp;
}

/* A shader's vertex factory parameters for a mesh: their virtual slot 0x14 (parameters, shader, mesh, element, view). */
template <class M> inline void factory_mesh(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t mesh, uint64_t index, uint32_t view)
{
    const uint32_t p = M::r32(shader + 0x64);
    if (!p) return;
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x14));
    ctx->gpr[1] = frame;
    ctx->gpr[3] = p;
    ctx->gpr[4] = shader;
    ctx->gpr[5] = mesh;
    ctx->gpr[6] = index;
    ctx->gpr[7] = view;
    if (code == 0x00251938) D3_CALL(M, ctx, 00251938);
    else d3_icall<M>(ctx, code);
}

/* One element of a mesh, once (012A16E0 to 012A1990). mesh_at: where the mesh is; element: what the light takes; info: the
 * mesh's scene info; pass: 1 for the front faces after the back ones; last: what 00604D48 gets as its last argument. */
template <class M, class P>
inline void draw_pass(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t mesh, uint32_t mesh_at, uint32_t info, uint32_t element,
                      uint32_t view, uint64_t index, uint32_t pass, uint32_t last)
{
    const uint32_t f = (uint32_t)frame;
    uint32_t vs = M::r32(policy + 0x18);
    factory_mesh<M>(ctx, frame, vs, mesh, index, view);
    M::w32(f + 0x84, M::r32(vs + 0x2C));
    ctx->gpr[1] = frame;
    if (!mesh_vertex::set<M>(ctx, vs + P::kVertex, f + 0x84, info, mesh, (uint32_t)index, view)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = vs + P::kVertex;
        ctx->gpr[4] = f + 0x84;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        D3_CALL(M, ctx, 01216C28);
    }
    mesh_light::screen_size<M>(ctx, f - 0xC0, vs + P::kScreen, vs, view + 372);
    vs = M::r32(policy + 0x18);
    uint32_t ps = M::r32(policy + 0x1C);
    const bool plain = M::r32(policy + 0x10) >> 28 & 1;
    P::template light<M>(ctx, frame, policy, view, info, vs ? vs + 108 : 0, !plain && ps ? ps + 108 : 0, vs, ps, element);
    ps = M::r32(policy + 0x1C);
    if (M::r32(policy + P::kColours) >> 31) {
        enum : uint32_t { kBlack = 0x01A0C2F8 };        /* 0, 0, 0, 1 */
        bool mark = pxc::set<M>(ps + P::kColour, 16, info ? info + 0x98 : (uint32_t)kBlack);
        mark |= pxc::set<M>(ps + P::kColour + 4, 16, info ? info + 0xA8 : (uint32_t)kBlack);
        if (mark) pxc::mark<M>();
    }
    factory_mesh<M>(ctx, frame, ps, mesh, index, view);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = ps + P::kPixel;
    ctx->gpr[4] = ps;
    ctx->gpr[5] = info;
    ctx->gpr[6] = mesh;
    ctx->gpr[7] = index;
    ctx->gpr[8] = view;
    ctx->gpr[9] = pass;
    D3_CALL(M, ctx, 00604FA8);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = policy;
    ctx->gpr[4] = view;
    ctx->gpr[5] = info;
    ctx->gpr[6] = mesh;
    ctx->gpr[7] = index;
    ctx->gpr[8] = pass;
    ctx->gpr[9] = last;
    D3_CALL(M, ctx, 00604D48);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = policy;
    ctx->gpr[4] = M::r32(mesh_at);
    ctx->gpr[5] = index;
    D3_CALL(M, ctx, 00604B20);
}

/* A mesh with several elements: its vertex factory names those the view sees, in an array at `array` (block, how many,
 * room) in the frame; one(index) draws each. */
template <class M, class One>
inline void seen_elements(ppu_context* ctx, uint64_t frame, uint32_t array, uint32_t element_mesh, uint32_t view, One&& one)
{
    M::fill(array, 0, 12);
    uint32_t mesh = M::r32(element_mesh);
    if (const uint32_t n = M::r32(mesh + 0xC0)) {
        M::w32(array + 8, n);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = 0;
        ctx->gpr[4] = n << 2;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        M::w32(array, (uint32_t)ctx->gpr[3]);
        mesh = M::r32(element_mesh);
    }
    const uint32_t factory = M::r32(mesh + 0xF0);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = factory;
    ctx->gpr[4] = view;
    ctx->gpr[5] = mesh;
    ctx->gpr[6] = array;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(factory) + 0x3C)));
    for (int32_t i = 0; i < (int32_t)M::r32(array + 4); i++) one((uint64_t)(int64_t)(int32_t)M::r32(M::r32(array) + (uint32_t)i * 4));
    if (const uint32_t p = M::r32(array)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 00010230);
    }
}

/* 012A1630, 012A2B6C(-, view, mesh of the list, record, &is the policy set). r1 as they are entered with. */
template <class M, class P> inline void draw_element(ppu_context* ctx, uint32_t view, uint32_t element, uint32_t link, uint32_t set)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x160;
    if (!M::r32(set)) {
        ctx->gpr[1] = frame;
        set_shared<M, P>(ctx, link + 24, view, link + P::kState);
        M::w32(set, 1);
    }
    const auto passes = [&](uint64_t index) {
        for (uint32_t pass = 0; pass < (M::r32(link + 0x28) >> 29 & 1) + 1; pass++) {
            const uint32_t mesh = M::r32(element + P::kMesh);
            draw_pass<M, P>(ctx, frame, link + 24, mesh, element + P::kMesh, M::r32(mesh + 0x10C), element, view, index, pass, (uint32_t)frame + 213);
        }
    };
    if (M::r32(M::r32(element + P::kMesh) + 0xC0) == 1) passes(0);
    else seen_elements<M>(ctx, frame, (uint32_t)frame + 0x88, element + P::kMesh, view, passes);
    ctx->gpr[1] = sp;
}

/* 01285FA8(the draw { view, back faces? }, the mesh { mesh, material, its scene info or 0, blend mode, kind of pass },
 * the light { light, bit 31: ... }, three words for its light): makes the policy on the stack and draws the mesh. */
template <class M> inline void draw_sky_lit(ppu_context* ctx, uint32_t d, uint32_t x, uint32_t y, uint32_t words)
{
    enum : uint32_t { kVertexType = 0x01AE5938, kPixelTypeColour = 0x01AE5D28, kPixelType = 0x01AE5C80 };
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x1B0;
    const uint32_t f = (uint32_t)frame, policy = f + 0xCC;
    ctx->gpr[1] = frame;
    uint32_t mesh = M::r32(x);
    const uint32_t material = M::r32(x + 4), mode = M::r32(x + 12), light = M::r32(y), bit = M::r32(y + 4);
    const uint32_t factory = M::r32(mesh + 0xF0), proxy = M::r32(mesh + 0xF4), info = M::r32(x + 8);
    const bool colours = info && M::r32(x + 16) != 2 && base_pass::coloured<M>(info);
    const float bias = d3_rf<M>(base_pass::kNear + 4);
    if (!mesh_policy::make<M>(policy, factory, proxy, material, false, false, bias, false)) {
        ctx->gpr[3] = policy;
        ctx->gpr[4] = factory;
        ctx->gpr[5] = proxy;
        ctx->gpr[6] = material;
        ctx->gpr[7] = ctx->gpr[8] = ctx->gpr[10] = 0;
        ctx->fpr[1] = bias;
        D3_CALL(M, ctx, 00605E5C);
    }
    M::w32(policy, mesh_policy::kVtable);
    M::w32(policy + 0x20, light);
    M::w32(policy + 0x24, (M::r32(policy + 0x24) & 0x7FFFFFFF) | (bit & 0x80000000));
    M::w32(policy + 0x28, mode);
    M::w32(policy + 0x2C, (M::r32(policy + 0x2C) & 0x03FFFFFF) | (uint32_t)colours << 31 | 0x40000000);
    const uint32_t type = base_pass::virt<M>(ctx, frame, factory, 0x28);
    const uint32_t vs = base_pass::shader<M>(ctx, frame, material, kVertexType, type);
    const uint32_t ps = base_pass::shader<M>(ctx, frame, material, colours ? kPixelTypeColour : kPixelType, type);
    M::w32(policy + 0x18, vs);
    M::w32(policy + 0x1C, ps);
    const uint32_t bound[3] = { M::r32(factory + 0x19C), M::r32(vs + 0x2C), M::r32(ps + 0x30) };
    for (uint32_t i = 0; i < 3; i++) {
        M::w32(f + 0x84 + 4 * i, bound[i]);
        base_pass::hold<M>(bound[i]);
    }
    set_shared<M, SkyLight>(ctx, policy, M::r32(d), f + 0x84);
    ctx->gpr[1] = frame;
    for (uint32_t i = 3; i-- > 0;) base_pass::let_go<M>(ctx, bound[i]);
    for (uint32_t index = 0; mesh = M::r32(x), (int32_t)index < (int32_t)M::r32(mesh + 0xC0); index++) {
        M::move(f + 0x9C, words, 12);
        draw_pass<M, SkyLight>(ctx, frame, policy, mesh, x, M::r32(x + 8), f + 0x9C, M::r32(d), index, M::r32(d + 4), f + 316);
    }
    ctx->gpr[1] = sp;
}

/* 012A692C, the same for the kind with neither (its meshes are 12 bytes, the mesh at +4). */
template <class M> inline void draw_plain(ppu_context* ctx, uint32_t view, uint32_t element, uint32_t link, uint32_t set)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xD0;
    const uint32_t policy = link + 24;
    if (!M::r32(set)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = policy;
        ctx->gpr[4] = view;
        ctx->gpr[5] = link + 52;
        D3_CALL(M, ctx, 0061A61C);
        M::w32(set, 1);
    }
    const auto passes = [&](uint64_t index) {
        for (uint32_t pass = 0; pass < (M::r32(link + 0x28) >> 29 & 1) + 1; pass++) {
            const uint32_t mesh = M::r32(element + 4);
            ctx->gpr[1] = frame;
            ctx->gpr[3] = policy;
            ctx->gpr[4] = view;
            ctx->gpr[5] = M::r32(mesh + 0x10C);
            ctx->gpr[6] = mesh;
            ctx->gpr[7] = index;
            ctx->gpr[8] = pass;
            ctx->gpr[9] = element;
            D3_CALL(M, ctx, 0061A4F4);
            ctx->gpr[1] = frame;
            ctx->gpr[3] = policy;
            ctx->gpr[4] = M::r32(element + 4);
            ctx->gpr[5] = index;
            D3_CALL(M, ctx, 00604B20);
        }
    };
    if (M::r32(M::r32(element + 4) + 0xC0) == 1) passes(0);
    else seen_elements<M>(ctx, frame, (uint32_t)frame + 0x70, element + 4, view, passes);
    ctx->gpr[1] = sp;
}

/* A list's meshes that the bit map (view) says are seen: draw(record, mesh, where "is the policy set" is). Answers
 * whether there were any. Policies lie all over the heap, each with a block of 8 bytes a mesh: both are fetched early. */
template <class M, uint32_t kLink, uint32_t kElement, class Draw> inline bool visible(uint32_t list, uint32_t map, uint32_t set, Draw&& draw)
{
    bool any = false;
    for (int32_t i = 0; i < (int32_t)M::r32(list + 4); i++) {
        const uint32_t order = M::r32(list) + (uint32_t)i * 4, links = M::r32(list + 12);
        if constexpr (!M::overlay) {
            const int32_t left = (int32_t)M::r32(list + 4) - i;
            if (left > 10) __builtin_prefetch(M::at(links + M::r32(order + 40) * kLink));
            if (left > 5) __builtin_prefetch(M::at(M::r32(links + M::r32(order + 20) * kLink)));
        }
        const uint32_t link = links + M::r32(order) * kLink;
        const uint32_t bits = M::r32(link);
        const int32_t n = (int32_t)M::r32(link + 16);
        if (n <= 0) continue;
        uint32_t words = M::r32(map + 16);
        if (!words) words = map;
        bool first = true;
        for (int32_t k = 0; k < n; k++) {
            if (__builtin_expect(!(M::r32(words + (M::r32(bits + k * 8) << 2)) & M::r32(bits + k * 8 + 4)), 1)) continue;
            if (first) M::w32(set, 0);
            first = false;
            draw(link, M::r32(link + 12) + (uint32_t)k * kElement, set);
            any = true;
            words = M::r32(map + 16);
            if (!words) words = map;
        }
    }
    return any;
}
}  // namespace draw_list
