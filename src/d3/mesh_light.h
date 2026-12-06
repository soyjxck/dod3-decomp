/*
 * What the drawing policies for meshes with light maps set for each mesh: the
 * light map's coordinates and textures (012394D8), the shadow map's
 * (012514E8), the sky light's colour (0033A388), the screen's size for
 * velocities (00188090). For those and for the draw lists (012A1630,
 * 012A2B6C).
 *
 * A shader here is UE3's FShader: +2C its vertex, +30 its pixel shader for
 * the RHI (+10 bit 31 asks 00018EF0, which is empty).
 * A parameter: 2 bytes where, 2 bytes how many bytes (0: the shader does not
 * have it); for a sampler, how many samplers.
 */
#pragma once
#include "d3/fade_sampler.h"
#include "d3/pixel_constants.h"

namespace mesh_light {
enum : uint32_t {
    kLodFloats = 0x002F42C0,    /* 1, 0, a large LOD */
    kMaxLod = 0x01A177A0,
};

/* A pixel shader parameter from floats held here, at most `most` (of 16) bytes; and marked. */
template <class M> inline void pixel(uint32_t parameter, uint32_t most, const float* v)
{
    uint32_t w[4];
    memcpy(w, v, (most + 3) & ~3u);
    if (pxc::set<M>(parameter, most, w)) pxc::mark<M>();
}

/* A vertex shader parameter of four floats (008B4D64; B: 008B4E20). stack: where the original keeps the four in its
 * frame, for the calls that have to go to the RHI's function; sp: that frame. */
template <class M, bool B = false>
inline void vertex(ppu_context* ctx, uint32_t sp, uint32_t stack, uint32_t shader, uint32_t parameter, const float* v)
{
    uint32_t n = M::r16(parameter + 2);
    if (!n) return;
    if (n > 16) n = 16;
    const uint32_t where = M::r16(parameter);
    if (n == 16) {
        const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent);
        if (gcm::room<M>(c, at, 24)) {
            M::w32(at, 0x00141EFC);
            M::w32(at + 4, where >> 4);
            for (uint32_t i = 0; i < 4; i++) d3_wf<M>(at + 8 + i * 4, v[i]);
            M::w32(c + gcm::kCurrent, at + 24);
            return;
        }
    }
    for (uint32_t i = 0; i < 4; i++) d3_wf<M>(stack + i * 4, v[i]);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32(shader + 0x2C);
    ctx->gpr[4] = 0;
    ctx->gpr[5] = where;
    ctx->gpr[6] = n;
    ctx->gpr[7] = stack;
    ctx->gpr[8] = (uint64_t)-1;
    if constexpr (B) D3_CALL(M, ctx, 008B4E20);
    else D3_CALL(M, ctx, 008B4D64);
}

/* The LOD bias of a texture whose newest mip level is fading in. */
template <class M> inline float fade(uint32_t texture)
{
    float t = (d3_rf<M>(fade_sampler::kFadeNow) - d3_rf<M>(texture + 0x30)) * d3_rf<M>(texture + 0x34);
    const float one = d3_rf<M>(kLodFloats);
    t = t - one >= 0.0f ? one : t;
    t = (float)-__builtin_fma((double)d3_rf<M>(texture + 0x2C), (double)t, -(double)d3_rf<M>(texture + 0x38));
    return d3_rf<M>(fade_sampler::kFadeOn) >= 0.0f ? t : d3_rf<M>(kLodFloats + 4);
}
/* A pixel shader sampler: a texture the engine may load in and out (so it is marked as used now). sp: the frame. */
template <class M>
inline void sampler(ppu_context* ctx, uint32_t sp, uint32_t shader, uint32_t index, uint32_t texture, float bias, float lowest, float highest)
{
    M::w64(texture + 0x20, M::r64(fade_sampler::kNow));
    fade_sampler::set<M>(ctx, sp, shader, index, M::r32(texture + 0x18), M::r32(texture + 0x14), bias, lowest, highest, 0);
}

/* 012394D8: the light map. sp: the stack pointer in it (its caller's less 110). lit: the mesh's light map numbers: +00
 * pixel shader scales, +20 two textures, +30 scale and offset of the coordinates. */
template <class M> inline void light_map(ppu_context* ctx, uint32_t sp, uint32_t vparams, uint32_t pparams, uint32_t vs, uint32_t ps, uint32_t lit)
{
    if (pparams && M::r16(pparams + 2)) {
        for (uint32_t k = 0; k < 2; k++) {
            const uint32_t texture = M::r32(M::r32(lit + 0x20 + k * 4) + 0xA8);
            sampler<M>(ctx, sp, M::r32(ps + 0x30), M::r16(pparams) + k, texture, fade<M>(texture), d3_rf<M>(kMaxLod), d3_rf<M>(kLodFloats + 8));
        }
    }
    if (M::r16(vparams + 2)) {
        const float v[4] = { d3_rf<M>(lit + 0x30), d3_rf<M>(lit + 0x34), d3_rf<M>(lit + 0x3C), d3_rf<M>(lit + 0x38) };
        vertex<M>(ctx, sp, sp + 0x80, vs, vparams, v);
    }
    if (pparams && pxc::set<M>(pparams + 4, 32, lit)) pxc::mark<M>();
}

/* 0033A388: the sky light's colour, and whether the mesh takes dynamic shadows. sp: the stack pointer in it. */
template <class M>
inline void sky_light(ppu_context* ctx, uint32_t sp, uint32_t policy, uint32_t view, uint32_t info, uint32_t pparams, uint32_t ps, uint32_t data)
{
    if (!pparams) return;
    uint32_t material = M::r32(policy);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = material;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(material) + 0x60)));
    const uint32_t other = (uint32_t)ctx->gpr[3];
    if (M::r16(pparams + 10)) {
        material = M::r32(policy);
        float scale = d3_rf<M>(info + 0xC0);
        if (M::r32(material + 0x134) && !((M::r32(M::r32(view) + 0x18) | 1) & 8)) scale = scale * d3_rf<M>(material + 0x130);
        const float v[4] = { d3_rf<M>(material + 0xC0) * scale, d3_rf<M>(material + 0xC4) * scale, d3_rf<M>(material + 0xC8) * scale,
                             other ? d3_rf<M>(other + 0x2CC) : d3_rf<M>(0x0008C3F0) };
        pixel<M>(pparams + 8, 16, v);
    }
    /* 006B2D58, 002674A0, 008B4F50: a parameter of four floats, all 1 or all 0 */
    const uint32_t flags = M::r32(data);
    if (M::r16(pparams + 38)) {
        const uint32_t to = pxc::kConstants + (M::r16(pparams + 36) & ~15u), f = M::r32(0x00089B90 + (flags >> 31) * 4);
        for (uint32_t i = 0; i < 4; i++) M::w32(to + i * 4, f);
        pxc::mark<M>();
    }
    const uint32_t shadow = M::r32(data + 4);
    if (shadow || (flags >> 30 & 1)) {          /* (006B2DD0 does nothing with neither) */
        ctx->gpr[1] = sp;
        ctx->gpr[3] = pparams + 36;
        ctx->gpr[4] = view;
        ctx->gpr[5] = ps;
        ctx->gpr[6] = flags >> 30 & 1;
        ctx->gpr[7] = shadow;
        D3_CALL(M, ctx, 006B2DD0);
    }
}

/* 012514E8: a mesh with a light map and a shadow map. sp: the stack pointer in it (its caller's less 120). */
template <class M>
inline void shadow_map(ppu_context* ctx, uint32_t sp, uint32_t policy, uint32_t view, uint32_t info, uint32_t vparams, uint32_t pparams,
                       uint32_t vs, uint32_t ps, uint32_t mesh)
{
    light_map<M>(ctx, sp - 0x110, vparams, pparams, vs, ps, mesh + 64);
    if (vparams && M::r16(vparams + 10)) {
        const float v[4] = { d3_rf<M>(mesh + 0x14), d3_rf<M>(mesh + 0x18), 0.0f, 0.0f };
        vertex<M>(ctx, sp, sp + 0x90, vs, vparams + 8, v);
    }
    const uint32_t pp = pparams ? pparams + 8 : 0;
    if (pp) {
        if (M::r16(pp + 0x3A)) {
            const float a = d3_rf<M>(mesh + 0x14), b = d3_rf<M>(mesh + 0x18), x = d3_rf<M>(mesh + 4), y = d3_rf<M>(mesh + 8);
            const float v[4] = { a / x, b / y, -(d3_rf<M>(mesh + 12) * a) / x + d3_rf<M>(mesh + 0x1C),
                                 -(d3_rf<M>(mesh + 16) * b) / y + d3_rf<M>(mesh + 0x20) };
            pixel<M>(pp + 0x38, 16, v);
        }
        if (M::r16(pp + 0x3E)) {
            const uint32_t texture = M::r32(mesh);
            sampler<M>(ctx, sp, M::r32(ps + 0x30), M::r16(pp + 0x3C), texture, fade<M>(texture), d3_rf<M>(kLodFloats + 8), d3_rf<M>(kLodFloats + 8));
        }
    }
    sky_light<M>(ctx, sp - 0xB0, policy, view, info, pp, ps, mesh + 36);
    if (pp && M::r16(pp + 0x42)) {
        const float v[4] = { d3_rf<M>(mesh + 0x2C), d3_rf<M>(mesh + 0x30), d3_rf<M>(mesh + 0x34), 0.0f };
        pixel<M>(pp + 0x40, 12, v);
    }
}

/* 00188090: the screen's size and the fade of the velocities. sp: the stack pointer in it (its caller's less C0). */
template <class M> inline void screen_size(ppu_context* ctx, uint32_t sp, uint32_t parameters, uint32_t vs, uint32_t from)
{
    if (!M::r16(parameters + 2) && !M::r16(parameters + 6)) return;
    const float zero = d3_rf<M>(0x00089B90), one = d3_rf<M>(0x00089B94);
    float f = d3_rf<M>(from + 16);
    const bool below = !((double)f - (double)zero >= 0.0);
    f = (double)f - (double)one >= 0.0 ? one : f;
    if (below) f = zero;
    const float c = d3_rf<M>(from + 12), d = d3_rf<M>(from + 20);
    const float v[4] = { d3_rf<M>(from), one / d3_rf<M>(from + 4), d3_rf<M>(from + 8), f };
    const float w[4] = { c - one >= 0.0f ? one : c, d - one >= 0.0f ? one : d, one / (float)(double)M::r32(0x01A248C8),
                         one / (float)(double)M::r32(0x01A248CC) };
    vertex<M, true>(ctx, sp, sp + 0x70, vs, parameters, v);
    vertex<M, true>(ctx, sp, sp + 0x80, vs, parameters + 4, w);
}
}  // namespace mesh_light
