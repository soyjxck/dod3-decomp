/*
 * What the base pass's drawing policy sets once for a run of meshes (01217FC0, with 01217640 for the fog).
 *
 * The policy: +04 vertex factory, +08 material proxy, +0C material, +18 vertex shader, +1C pixel shader, +24 blend mode,
 * +28 bits (30: lit on both sides, 29 and 27: which blend state for mode 2, 26: fog).
 * A shader: +10 bit 31 (always set), +2C (vertex) or +30 (pixel) its RHI object, +64 its vertex factory's parameters.
 * A vertex factory: +14 streams (buffer, stride or offset, per instance; 12 bytes each), +D4 their number.
 */
#pragma once
#include "d3/draw.h"
#include "d3/material_pixel.h"
#include "d3/mesh_policy.h"
#include "d3/scene_textures.h"
#include "d3/skin_vertex.h"
#include "d3/uniform_cache.h"
#include "d3/vertex_params.h"

namespace base_pass {
template <class M> inline uint32_t virt(ppu_context* ctx, uint64_t frame, uint32_t object, uint32_t slot)
{
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = frame;
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(object) + slot)));
    ctx->gpr[1] = r1;
    return (uint32_t)ctx->gpr[3];
}
/* A material's virtual functions: for the known class, one or two loads (see mesh_policy.h). */
template <class M> inline uint32_t owner(uint32_t material) { return M::r32(material) == mesh_policy::kMaterialVtable ? M::r32(material + mesh_policy::kOwner) : 0; }
/* slot 0xEC: the blend mode */
template <class M> inline uint32_t blend_mode(ppu_context* ctx, uint64_t frame, uint32_t material)
{
    if (M::r32(material) != mesh_policy::kMaterialVtable) return virt<M>(ctx, frame, material, 0xEC);
    return M::r32(material + 0xA0) ? M::r32(material + 0x9C) : M::r8(M::r32(material + mesh_policy::kOwner) + 0x3CC);
}
/* slot 0xF0: the lighting model */
template <class M> inline uint32_t lighting_model(ppu_context* ctx, uint64_t frame, uint32_t material)
{
    const uint32_t o = owner<M>(material);
    return o ? M::r8(o + 0x3CD) : virt<M>(ctx, frame, material, 0xF0);
}

/* 01217640(parameters, vertex factory, -, material, view, fog on?, shader). `sp`: the r1 it would be called with. */
template <class M>
inline void fog(ppu_context* ctx, uint64_t sp, uint32_t self, uint32_t factory, uint32_t material, uint32_t view, bool on, uint32_t shader)
{
    enum : uint32_t { kZero = 0x015E1150, kOne = 0x015E1160, kMatrix = 0x01A1DE60, kConst = 0x00089B90 };   /* kConst: 0, 1 */
    const uint64_t frame = sp - 0xD0;
    const uint32_t f = (uint32_t)frame;
    const auto set = [&](uint32_t at, uint32_t most, uint32_t data) { vparam::set<M>(ctx, frame, shader, self + at, most, data); };
    if (on) {
        const uint32_t o = owner<M>(material);
        on = o ? M::r32(o + 0x624) >> 24 & 1 : virt<M>(ctx, frame, material, 0x34) != 0;
    }
    if (on && virt<M>(ctx, frame, factory, 0x30) && virt<M>(ctx, frame, factory, 0x2C)) on = false;
    if (!on) {
        M::w32(f + 0x84, 0);
        set(0, 4, f + 0x84);
        set(0x1C, 16, kZero);
        set(0x20, 16, kZero);
        set(0x24, 64, kMatrix);
        set(0x14, 16, kZero);
        set(0x18, 16, kOne);
        set(0x28, 16, kZero);
        return;
    }
    const bool sphere = M::r32(view + 0xF38) >> 31;
    M::w32(f + 0x80, M::r32(kConst + (sphere ? 4 : 0)));
    set(0, 4, f + 0x80);
    if (sphere) {
        set(4, 16, view + 3840);
        if (vparam::bytes_of<M>(self + 8)) {
            M::move(f + 0x70, view + 0xF10, 12);
            d3_wf<M>(f + 0x7C, d3_rf<M>(kConst + 4) - d3_rf<M>(view + 0xF34));
            set(8, 16, f + 0x70);
        }
        set(0xC, 12, view + 3868);
        set(0x10, 12, view + 3880);
        return;
    }
    const float add = d3_rf<M>(view + 0x258);
    for (uint32_t i = 0; i < 16; i += 4) {
        d3_wf<M>(f + 0x88 + i, d3_rf<M>(view + 0xE70 + i) + add);
        d3_wf<M>(f + 0x98 + i, d3_rf<M>(view + 0xE80 + i) + add);
    }
    set(0x1C, 16, f + 0x88);
    set(0x20, 16, f + 0x98);
    set(0x24, 64, view + 3760);
    set(0x14, 16, view + 3728);
    set(0x18, 16, view + 3744);
    set(0x28, 16, view + 3824);
}

/* A static blend state (its object is made the first time), set: what 008B25D0 does. */
template <class M> inline void blend(ppu_context* ctx, uint64_t frame, uint32_t object, uint32_t vtable, uint32_t made)
{
    if (__builtin_expect(!M::r8(made), 0)) {
        M::w32(object + 8, 0);
        M::w32(object + 0xC, 0);
        M::w32(object + 0x14, 0);
        M::w32(object + 0x10, M::r32(object + 0x10) & 0x7FFFFFFF);
        M::w32(object, vtable);
        const uint64_t r1 = ctx->gpr[1];
        ctx->gpr[1] = frame;
        ctx->gpr[3] = object;
        D3_CALL(M, ctx, 002684C4);
        ctx->gpr[1] = r1;
        M::w8(made, 1);
    }
    const uint32_t s = M::r32(object + 0x14);
    const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent);
    if (__builtin_expect(!gcm::room<M>(c, at, 28), 0)) {
        const uint64_t r1 = ctx->gpr[1];
        ctx->gpr[1] = frame;
        ctx->gpr[3] = s;
        D3_CALL(M, ctx, 008B25D0);
        ctx->gpr[1] = r1;
        return;
    }
    M::w32(at, 0x00040310);
    M::w32(at + 4, M::r32(s + 8));
    M::w32(at + 8, 0x00080314);
    M::w32(at + 12, M::r16(s + 0xE) | (uint32_t)M::r16(s + 0x1A) << 16);
    M::w32(at + 16, M::r16(s + 0x10) | (uint32_t)M::r16(s + 0x1C) << 16);
    M::w32(at + 20, 0x00040320);
    M::w32(at + 24, M::r16(s + 0xC) | (uint32_t)M::r16(s + 0x18) << 16);
    M::w32(c + gcm::kCurrent, at + 28);
    M::w32(0x01A2A7D0, M::r32(s + 0x20));
    M::w16(0x0199E760, M::r16(s + 0x24));
    M::w8(0x01A2A7D4, M::r8(s + 0x26));
    M::w64(draw::kDirty, M::r64(draw::kDirty) | 4);
}
/* ... the one for a blend mode. */
template <class M> inline void blend_for(ppu_context* ctx, uint64_t frame, uint32_t mode, uint32_t bits)
{
    switch (mode) {
    case 1: case 8: return;
    case 2:
        if (bits >> 29 & 1) return blend<M>(ctx, frame, 0x01AE2B88, 0x016CC960, 0x01AE2BA0);
        if (bits >> 27 & 1) return blend<M>(ctx, frame, 0x01AE2BA8, 0x016CC990, 0x01AE2BC0);
        return blend<M>(ctx, frame, 0x01ADC234, 0x01682310, 0x01ADC250);
    case 3:
        if (M::r32(0x01A12E24)) return blend<M>(ctx, frame, 0x01AE2BC8, 0x016CC9C0, 0x01AE2BE0);
        return blend<M>(ctx, frame, 0x01AD88A0, 0x0165CC6C, 0x01AD88B8);
    case 4: return blend<M>(ctx, frame, 0x01AE2E48, 0x016CF1D4, 0x01AE2E60);
    case 5: return blend<M>(ctx, frame, 0x01AE2E68, 0x016CF204, 0x01AE2E80);
    case 6: return blend<M>(ctx, frame, 0x01ADC234, 0x01682310, 0x01ADC250);
    case 7: return blend<M>(ctx, frame, 0x01AE2E88, 0x016CF234, 0x01AE2EA0);
    }
}

/* A vertex factory's streams: 008B593C for each. */
template <class M> inline void streams(ppu_context* ctx, uint64_t frame, uint32_t factory)
{
    const uint32_t n = M::r32(factory + 0xD4);
    if (!n) return;
    bool any = false;
    uint32_t e = factory + 0x14, s = draw::kStreams;
    for (uint32_t i = 0; i < n; i++, e += 12, s += 20) {
        const uint32_t now = M::r32(M::r32(e) + 0x14), stride = M::r32(e + 4), instanced = M::r32(e + 8);
        const uint32_t divider = M::r32(factory + 0x1BC), instances = M::r32(factory + 0x1C0);
        const uint32_t old = M::r32(s);
        const uint32_t refs = old ? M::r32(old + 4) : 1;
        if (__builtin_expect(old != now ? (old && refs == 1) || (!old && !now) : !refs, 0)) {       /* the last reference, and the like */
            const uint64_t r1 = ctx->gpr[1];
            ctx->gpr[1] = frame;
            ctx->gpr[3] = i;
            ctx->gpr[4] = now;
            ctx->gpr[5] = stride;
            ctx->gpr[6] = 0;
            ctx->gpr[7] = instanced;
            ctx->gpr[8] = divider;
            ctx->gpr[9] = instances;
            D3_CALL(M, ctx, 008B593C);
            ctx->gpr[1] = r1;
            continue;
        }
        if (old != now) {
            M::w32(s, now);
            if (now) M::w32(now + 4, M::r32(now + 4) + 1);
            if (old) M::w32(old + 4, M::r32(old + 4) - 1);
        }
        M::w32(s + 4, stride);
        M::w32(s + 8, 0);
        M::w32(s + 0xC, instanced);
        M::w32(s + 0x10, divider);
        M::w32(0x0199E75C, instances);
        any = true;
    }
    if (any) M::w64(draw::kDirty, M::r64(draw::kDirty) | 3);
}

/* A shader's vertex factory parameters: their virtual slot 0x10 (parameters, shader, factory, view). */
template <class M> inline void factory_set(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t factory, uint32_t view)
{
    const uint32_t p = M::r32(shader + 0x64);
    if (!p) return;
    const uint32_t vt = M::r32(p);
    if (vt == 0x0165A1E0) return;       /* nothing (a blr) */
    const uint32_t code = M::r32(M::r32(vt + 0x10));
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = frame;
    ctx->gpr[3] = p;
    ctx->gpr[4] = shader;
    ctx->gpr[5] = factory;
    ctx->gpr[6] = view;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = r1;
}
/* The context of the material's values, on the stack: see uniform_expr.h. */
template <class M> inline void context(uint32_t at, uint32_t proxy, uint32_t material, uint32_t view)
{
    M::w32(at, proxy);
    M::w32(at + 4, material);
    const uint32_t family = M::r32(view);
    M::w32(at + 8, M::r32(family + 0x28));
    M::w32(at + 12, M::r32(family + 0x30));
    M::w32(at + 16, view);
    M::w32(at + 20, 1);
    M::w32(at + 24, 0);
}

/* 01217B98, for a vertex shader that takes none of the material's values: only the cache is brought up to date. */
template <class M> inline bool vertex_values(ppu_context* ctx, uint64_t sp, uint32_t self, uint32_t set, uint32_t context, uint32_t cache)
{
    if ((int32_t)M::r32(self + 0x44) > 0 || (int32_t)M::r32(self + 0x50) > 0 || (int32_t)M::r32(self + 0x5C) > 0) return false;
    if (M::r16(self + 0xA) | M::r16(self + 0xE) | M::r16(self + 0x1A)) return false;
    return uniform_cache::run<M>(ctx, cache, set, context, !M::r32(M::r32(context) + 4), sp - 0x110);
}
/* 00605AC8(parameters, pixel shader, context, depth). r1 as it is entered with. */
template <class M> inline bool pixel_values(ppu_context* ctx, uint32_t p, uint32_t shader, uint32_t context, uint32_t depth)
{
    if ((int32_t)M::r32(p + 0x68) > 0 || M::r16(p + 0x92) || !scene_textures::simple<M>(p + 0x70)) return false;
    const uint32_t rhi = M::r32(shader + 0x30), view = M::r32(context + 0x10);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x100;
    if (material_pixel::set<M>(ctx, p, rhi, M::r32(M::r32(context + 4) + 0x68) + 204u, context, M::r32(context) + 8u)) {
        bool mark = pxc::set<M>(p + 0x10, 64, view + 816);
        mark |= pxc::set<M>(p + 0x14, 64, view + 464);
        if (mark) pxc::mark<M>();
        scene_textures::set<M>(ctx, p + 0x70, view, rhi, scene_textures::kState, scene_textures::kColour, depth);
        ctx->gpr[1] = sp;
        return true;
    }
    ctx->gpr[1] = sp;
    return false;
}

/* 01217FC0(policy, view, bound shader state) */
template <class M> inline void set_shared(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t state)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x100;
    const uint32_t f = (uint32_t)frame;
    const uint32_t factory = M::r32(policy + 4), proxy = M::r32(policy + 8), material = M::r32(policy + 0xC);
    const uint32_t vs = M::r32(policy + 0x18), bits = M::r32(policy + 0x28);
    ctx->gpr[1] = frame;

    factory_set<M>(ctx, frame, vs, factory, view);
    context<M>(f + 0x9C, proxy, material, view);
    const uint32_t vertex = M::r32(vs + 0x2C);
    if (__builtin_expect(!vertex_values<M>(ctx, frame, vs + 0x6C, M::r32(material + 0x68) + 252, f + 0x9C, proxy + 48), 0)) {
        ctx->gpr[3] = vs + 0x6C;
        ctx->gpr[4] = vertex;
        ctx->gpr[5] = M::r32(material + 0x68) + 252;
        ctx->gpr[6] = f + 0x9C;
        ctx->gpr[7] = proxy + 48;
        D3_CALL(M, ctx, 01217B98);
    }
    fog<M>(ctx, frame, vs + 0xD0, factory, material, view, bits >> 26 & 1, vertex);

    const uint32_t ps = M::r32(policy + 0x1C);
    factory_set<M>(ctx, frame, ps, factory, view);
    context<M>(f + 0x80, proxy, material, view);
    if (__builtin_expect(!pixel_values<M>(ctx, ps + 0x6C, ps, f + 0x80, 0), 0)) {
        ctx->gpr[3] = ps + 0x6C;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = f + 0x80;
        ctx->gpr[6] = 0;
        D3_CALL(M, ctx, 00605AC8);
    }

    if (const uint32_t bytes = M::r16(ps + 0x12E)) {
        uint32_t lit = 0;
        if (mesh_policy::translucent(blend_mode<M>(ctx, frame, material))) lit = lighting_model<M>(ctx, frame, material) != 2;
        const bool other = !((M::r32(M::r32(view) + 0x18) | 1) & 2) || ((bits >> 30 & 1) && lit);
        const uint32_t a = M::r32(0x001B3914), b = M::r32(0x001B3910);
        const uint32_t rgb = other ? b : a;
        M::w32(f + 0x70, rgb);
        M::w32(f + 0x74, rgb);
        M::w32(f + 0x78, rgb);
        M::w32(f + 0x7C, other ? a : b);
        ctx->gpr[3] = M::r32(ps + 0x30);
        ctx->gpr[4] = 0;
        ctx->gpr[5] = M::r16(ps + 0x12C);
        ctx->gpr[6] = bytes < 16 ? bytes : 16;
        ctx->gpr[7] = f + 0x70;
        D3_CALL(M, ctx, 008AF3D4);
    }

    const uint32_t mode = M::r32(policy + 0x24);
    uint32_t use = mode;
    bool zero = false;
    if (mesh_policy::translucent(mode)) {
        const uint32_t m = virt<M>(ctx, frame, proxy, 0);
        if (const uint32_t o = owner<M>(m)) zero = (M::r32(o + 0x624) >> 20 & 1) && mesh_policy::translucent(M::r8(o + 0x3CC));
        else zero = virt<M>(ctx, frame, m, 0x38) != 0;
    }
    if (zero) use = 0;
    if (use >= 1 && use <= 8) blend_for<M>(ctx, frame, use, bits);
    else if (use != mode) blend<M>(ctx, frame, 0x01AD8818, 0x0165BD34, 0x01AD8830);

    streams<M>(ctx, frame, factory);
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 008B3D00);
    ctx->gpr[1] = sp;
}
}  // namespace base_pass
