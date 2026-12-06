/*
 * 008B5308, "set pixel shader sampler", for bodies that set several: the same as src/fn/008B5308_SetSampler.cpp, with
 * its floats as arguments, and without the stores that change nothing.
 *
 * A texture here:  +14 the hardware texture, +18 its sampler state, +20 when it was last used (a double), +2C how far
 * its LOD bias fades, +30 when the fade began, +34 1 / how long it takes, +38 what is taken away.
 */
#pragma once
#include "d3/gcm.h"

namespace fade_sampler {
enum : uint32_t {
    kUnits = 0x01A2A5DC,        /* the texture set on each unit */
    kGamma = 0x01A2A61C,        /* how many set textures are of the formats 13 and 155 */
    kOther = 0x01A2A620,        /* ... of the format 154 */
    kUsed = 0x01A2A5B0,         /* a bit for each unit with a texture */
    kUnitBit = 0x01988378,      /* 1 << unit */
    kFloats = 0x008B52F8,       /* 1e-8, 256, 0: in the code, never written */
    kNow = 0x019BD690,          /* the time of this frame, a double */
    kFadeNow = 0x01A1CBAC,      /* the clock of the fades */
    kFadeOn = 0x0199AE1C,       /* a float: fade at all? (below 0: no) */
};

inline uint32_t cut(double v, double lo, double scale)
{
    const float y = (float)(v * scale);
    const double d = y;
    if (!(d >= lo)) return (uint32_t)(int32_t)lo;
    return d >= 4095.0 ? 4095u : (uint32_t)(int32_t)d;
}

/* False: the lifted body has to do it, nothing is written. `lowest` and `highest`: below 0 means none. */
template <class M>
inline bool put(uint32_t shader, uint32_t index, uint32_t state, uint32_t tex, double bias, double lowest, double highest, bool one_level)
{
    if (!M::r32(shader + 0x24)) return false;       /* its code is not unpacked yet */
    if (index >= M::r16(M::r32(shader + 0x2C) + 0x14)) return true;
    const uint32_t unit = M::r8(M::r32(shader + 0x30) + index);
    if (unit == 255) return true;
    const uint32_t c = M::r32(gcm::kContext);
    const uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 60)) return false;

    const uint32_t before = M::r32(kUnits + unit * 4);
    const uint32_t format = M::r8(tex + 0x20), f = format & ~0x60u;
    uint32_t f0 = 0xFFFFFFFFu;
    if (before == tex) f0 = f;
    else {
        if (before) f0 = M::r8(before + 0x20) & ~0x60u;
        M::w32(kUnits + unit * 4, tex);
    }
    if (f0 != f) {
        const int32_t gamma = (f == 155 || f == 13) - (f0 == 155 || f0 == 13), other = (f == 154) - (f0 == 154);
        if (gamma) M::w32(kGamma, M::r32(kGamma) + gamma);
        if (other) M::w32(kOther, M::r32(kOther) + other);
    }
    const uint32_t used = M::r32(kUsed), bit = M::r32(kUnitBit + unit * 4);
    if ((used & bit) != bit) M::w32(kUsed, used | bit);

    const uint32_t m = 0x00040000 | unit << 5;
    M::w32(at, (0x00080000 | unit << 5) + 0x1A00);
    M::w32(at + 4, M::r32(tex + 0x34));
    M::w32(at + 8, 8u | format << 8 | (M::r8(tex + 0x2E) + 1u) | M::r8(tex + 0x23) << 2 | M::r8(tex + 0x22) << 4 |
                       M::r8(tex + 0x21) << 16);
    M::w32(at + 12, m + 0x1A18);
    M::w32(at + 16, (uint32_t)M::r16(tex + 0x28) << 16 | M::r16(tex + 0x2A));
    M::w32(at + 20, (0x00040000 | unit << 2) + 0x1840);
    M::w32(at + 24, (uint32_t)M::r16(tex + 0x2C) << 20 | M::r32(tex + 0x30));
    M::w32(at + 28, m + 0x1A10);
    M::w32(at + 32, M::r32(tex + 0x24));

    /* the constants: read in the check, which changes them too */
    const double least = M::overlay ? (double)d3_rf<M>(kFloats) : (double)1e-8f;
    const double scale = M::overlay ? (double)d3_rf<M>(kFloats + 4) : 256.0;
    const double zero = M::overlay ? (double)d3_rf<M>(kFloats + 8) : 0.0;
    uint32_t b = 0;
    if (__builtin_fabs(bias) >= least) b = cut(bias, -4096.0, scale) & 0x1FFF;
    const uint32_t lo = lowest < zero ? 0 : cut(lowest, 0.0, scale);
    const uint32_t hi = highest < zero ? 3072 : cut(highest, 0.0, scale);
    const uint32_t mini = one_level ? 4u : M::r8(state + 0xB);
    M::w32(at + 36, m + 0x1A14);
    M::w32(at + 40, b | mini << 16 | 0x2000u | (uint32_t)M::r8(state + 0xC) << 24);
    M::w32(at + 44, m + 0x1A08);
    M::w32(at + 48, (uint32_t)M::r8(state + 8) | (uint32_t)M::r8(state + 9) << 8 | (uint32_t)M::r8(state + 0xA) << 16 |
                        (M::r32(tex + 0x3C) & 0xFF) << 12 | 0x60000000u | ((M::r32(tex + 0x4C) >> 11 & 1) ? 7u << 20 : 0));
    M::w32(at + 52, m + 0x1A0C);
    M::w32(at + 56, 0x80000000u | lo << 19 | hi << 7 | (uint32_t)M::r8(state + 0xD) << 4);
    M::w32(c + gcm::kCurrent, at + 60);
    return true;
}

/* put, or the game's own routine. `frame`: the r1 it is called with (its stack argument goes to frame + 0x70). */
template <class M>
inline void set(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t index, uint32_t state, uint32_t tex, float bias, float lowest,
                float highest, uint32_t one_level)
{
    if (__builtin_expect(put<M>(shader, index, state, tex, bias, lowest, highest, one_level != 0), 1)) return;
    const uint64_t r1 = ctx->gpr[1];
    M::w64((uint32_t)frame + 0x70, one_level);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = shader;
    ctx->gpr[4] = index;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = state;
    ctx->gpr[7] = tex;
    ctx->fpr[1] = bias;
    ctx->fpr[2] = lowest;
    ctx->fpr[3] = highest;
    D3_CALL(M, ctx, 008B5308);
    ctx->gpr[1] = r1;
}
/* a context's "one level" flag as a highest LOD */
inline float highest(uint32_t one_level) { return one_level ? 3.0f : -1.0f; }
}  // namespace fade_sampler
