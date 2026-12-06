/*
 * 01217218, a material's pixel shader values for a draw: (parameters, shader's RHI object, the material's expressions,
 * context, cache). Works out the expressions (uniform_expr.h) unless the cache has this frame's, then sets the
 * constants, the textures and three matrices and vectors of the view. r1 as 01217218 is entered with.
 *
 * Parameters:  +08 +0C +18 the view's; +40 scalars, +4C vectors, +58 textures: lists of { i32 which value, u16 byte
 * offset (or sampler), u16 bytes }, then their number.
 */
#pragma once
#include "d3/fade_sampler.h"
#include "d3/pixel_constants.h"
#include "d3/uniform_expr.h"

namespace material_pixel {
enum : uint32_t {
    kScalars = 0x40, kVectors = 0x4C, kTextures = 0x58,
    kFloats = 0x002F42C0,       /* in the code: 1, 0, -1 */
};

/* False: it has to be done by the lifted body; nothing is done yet. */
template <class M> inline bool set(ppu_context* ctx, uint32_t self, uint32_t shader, uint32_t set, uint32_t context, uint32_t cache)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x110;
    if (!M::r32(context + 0x14)) return false;         /* no cache to keep them in */
    const bool force = !M::r32(M::r32(context) + 4);
    if (!uexpr::update<M>(ctx, cache, set, context, force, frame)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = cache;
        ctx->gpr[4] = set;
        ctx->gpr[5] = context;
        ctx->gpr[6] = force;
        D3_CALL(M, ctx, 00182F74);
        ctx->gpr[1] = sp;
    }

    bool any = false;
    int32_t n = (int32_t)M::r32(self + kScalars + 4);
    if (n > 0) {
        const int32_t have = ((int32_t)M::r32(set + 0x10) + 3) / 4;
        uint32_t at = M::r32(self + kScalars);
        for (; n; n--, at += 8) {
            const int32_t i = (int32_t)M::r32(at);
            if (i >= have) continue;
            const uint32_t bytes = M::r16(at + 6);
            if (!bytes) continue;
            pxc::copy<M>(M::r16(at + 4), bytes, 16, M::r32(cache + 4) + (uint32_t)i * 16);
            any = true;
        }
    }
    n = (int32_t)M::r32(self + kVectors + 4);
    if (n > 0) {
        const int32_t have = (int32_t)M::r32(set + 4);
        uint32_t at = M::r32(self + kVectors);
        for (; n; n--, at += 8) {
            const int32_t i = (int32_t)M::r32(at);
            if (i >= have) continue;
            const uint32_t bytes = M::r16(at + 6);
            if (!bytes) continue;
            pxc::copy<M>(M::r16(at + 4), bytes, 16, M::r32(cache + 0x10) + (uint32_t)i * 16);
            any = true;
        }
    }
    if (any) pxc::mark<M>();

    n = (int32_t)M::r32(self + kTextures + 4);
    if (n > 0) {
        const int32_t have = (int32_t)M::r32(set + 0x1C);
        uint32_t at = M::r32(self + kTextures);
        for (; n; n--, at += 8) {
            const int32_t i = (int32_t)M::r32(at);
            if (i >= have || !M::r16(at + 6)) continue;
            const uint32_t tex = M::r32(M::r32(cache + 0x1C) + (uint32_t)i * 4);
            const float one = d3_rf<M>(kFloats);
            float t = (d3_rf<M>(fade_sampler::kFadeNow) - d3_rf<M>(tex + 0x30)) * d3_rf<M>(tex + 0x34);
            t = t - one >= 0.0f ? one : t;
            float bias = -(float)__builtin_fma((double)d3_rf<M>(tex + 0x2C), (double)t, -(double)d3_rf<M>(tex + 0x38));
            if (!(d3_rf<M>(fade_sampler::kFadeOn) >= 0.0f)) bias = d3_rf<M>(kFloats + 4);
            const uint32_t one_level = M::r32(context + 0x18);
            M::w64(tex + 0x20, M::r64(fade_sampler::kNow));
            fade_sampler::set<M>(ctx, frame, shader, M::r16(at + 4), M::r32(tex + 0x18), M::r32(tex + 0x14), bias, d3_rf<M>(kFloats + 8),
                            fade_sampler::highest(one_level), one_level);
        }
    }

    const uint32_t view = M::r32(context + 0x10);
    any = pxc::set<M>(self + 8, 64, view + 96);
    any |= pxc::set<M>(self + 0xC, 64, view + 752);
    any |= pxc::set<M>(self + 0x18, 16, view + 880);
    if (any) pxc::mark<M>();
    return true;
}
}  // namespace material_pixel
