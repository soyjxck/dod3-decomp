/*
 * 00702460, the parameters a pixel shader has for the scene's own pictures: the scene colour's and the depth's sampler, the
 * two constants that turn a screen position into theirs (008B50E8), a switch. The parameters are 4 bytes each from `p`:
 * +0 scene colour, +4 depth, +8 -, +0xC screen position, +0x10 depth range, +0x14 -, +0x18 the switch.
 *
 * 007028F0 calls it with the filter 0 (the state 01AD8798) and the scene's own colour (01A24948).
 */
#pragma once
#include "d3/pixel_constants.h"
#include "d3/sampler.h"

namespace scene_textures {
enum : uint32_t {
    kState = 0x01AD8798,        // a static sampler state: its RHI object at +0x14, 1 at +0x18 when it has been made
    kTargets = 0x01A247F0,
    kColour = 0x01A24948,
    kColourOther = 0x01A24A78,
    kDepth = 0x01A24978,
    kAlways = 0x01A12AB8,
    kFloats = 0x00606800,       // in the code: the LOD bias, the lowest and highest LOD
};

template <class M> inline void sample(ppu_context* ctx, uint32_t shader, uint32_t parameter, uint32_t state, uint32_t tex)
{
    const double bias = d3_rf<M>(kFloats), lod = d3_rf<M>(kFloats + 4);
    const uint32_t index = M::r16(parameter);
    if (sampler::set<M>(shader, index, state, tex, bias, lod, lod, false)) return;
    ctx->gpr[3] = shader;
    ctx->gpr[4] = index;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = state;
    ctx->gpr[7] = tex;
    ctx->fpr[1] = bias;
    ctx->fpr[2] = ctx->fpr[3] = lod;
    M::w64((uint32_t)ctx->gpr[1] + 0x70, 0);
    D3_CALL(M, ctx, 008B5308);
}

/* True if every part of it can be done here: then set() is to be called. */
template <class M> inline bool simple(uint32_t p)
{
    return !M::r16(p + 0x16) && ((!M::r16(p + 2) && !M::r16(p + 6)) || M::r8(kState + 0x18));
}
/* r1 must leave room for a call. `shader` is the RHI's; `state` filters the scene colour, whose address is at `colour`. */
template <class M>
inline void set(ppu_context* ctx, uint32_t p, uint32_t view, uint32_t shader, uint32_t state, uint32_t colour, uint32_t depth)
{
    if (M::r16(p + 2)) sample<M>(ctx, shader, p, M::r32(state + 0x14), M::r32(M::r32(view + 0x4FC) ? (uint32_t)kColourOther : colour));
    if (M::r16(p + 6) && (M::r32(kAlways) || depth == 1))
        if (const uint32_t tex = M::r32(kDepth)) sample<M>(ctx, shader, p + 4, M::r32(kState + 0x14), tex);
    bool mark = pxc::set<M>(p + 0xC, 16, view + 1232);
    mark |= pxc::set<M>(p + 0x10, 16, view + 1248);
    if (mark) pxc::mark<M>();
    if (M::r16(p + 0x1A)) {
        const uint32_t on = M::r32(kTargets + 0x18) && !M::r32(view + 0x4FC);
        ctx->gpr[3] = shader;
        ctx->gpr[4] = p + 0x18;
        ctx->gpr[5] = on;
        D3_CALL(M, ctx, 002674A0);
    }
}
}  // namespace scene_textures
