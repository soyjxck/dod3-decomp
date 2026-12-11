// D3FN 008B5308 SetSampler ret=r3 depth=2
// The render thread's "set pixel shader sampler": (shader, sampler index, -, sampler state, texture, -, -, -, float
// LOD bias, lowest LOD, highest LOD; on the stack: no mipmaps). Looks up the texture unit, counts the textures that
// need a colour conversion, and writes the texture's, its filter's, its addressing's and its LOD's words: fifteen,
// which the guest emits through E2060C/E21F38, E1E564, E1E648 and E1DF8C.
// r3 handed back as the PPC leaves it (pointer target): the shader's sampler count when the index is past it or its unit is
// 255, else the context E1DF8C was given (its room path leaves r3 alone).
#include "d3/gcm.h"

D3_LIFTED_DECL(008B5308);

namespace {
enum : uint32_t {
    kUnits = 0x01A2A5DC,        // the texture set on each unit
    kGamma = 0x01A2A61C,        // how many set textures are of the formats 13 and 155
    kOther = 0x01A2A620,        // ... of the format 154
    kUsed = 0x01A2A5B0,         // a bit for each unit with a texture
    kUnitBit = 0x01988378,      // 1 << unit
    kFloats = 0x008B52F8,       // 1e-8, 256, 0: in the code, never written
};

inline uint32_t cut(double v, double lo, double scale)
{
    const float y = (float)(v * scale);
    const double d = y;
    if (!(d >= lo)) return (uint32_t)(int32_t)lo;
    return d >= 4095.0 ? 4095u : (uint32_t)(int32_t)d;
}
}  // namespace

template <class M> void d3_SetSampler(ppu_context* ctx)
{
    const uint32_t shader = (uint32_t)ctx->gpr[3], index = (uint32_t)ctx->gpr[4];
    const uint32_t state = (uint32_t)ctx->gpr[6], tex = (uint32_t)ctx->gpr[7];
    const double bias = ctx->fpr[1], lowest = ctx->fpr[2], highest = ctx->fpr[3];
    if (!M::r32(shader + 0x24)) return D3_LIFTED(M, ctx, 008B5308);        // its code is not unpacked yet
    if (index >= M::r16(M::r32(shader + 0x2C) + 0x14)) { ctx->gpr[3] = M::r16(M::r32(shader + 0x2C) + 0x14); return; }
    const uint32_t unit = M::r8(M::r32(shader + 0x30) + index);
    if (unit == 255) { ctx->gpr[3] = M::r16(M::r32(shader + 0x2C) + 0x14); return; }
    const uint32_t c = M::r32(gcm::kContext);
    const uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 60)) return D3_LIFTED(M, ctx, 008B5308);

    uint32_t gamma = M::r32(kGamma), other = M::r32(kOther);
    const uint32_t before = M::r32(kUnits + unit * 4);
    if (before) {
        const uint32_t f = M::r8(before + 0x20) & ~0x60u;
        gamma -= f == 155 || f == 13;
        other -= f == 154;
    }
    const uint32_t format = M::r8(tex + 0x20), f = format & ~0x60u;
    M::w32(kGamma, gamma + (f == 155 || f == 13));
    M::w32(kOther, other + (f == 154));
    M::w32(kUnits + unit * 4, tex);
    M::w32(kUsed, M::r32(kUsed) | M::r32(kUnitBit + unit * 4));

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

    // the constants: read in the check, which changes them too
    const double least = M::overlay ? (double)d3_rf<M>(kFloats) : (double)1e-8f;
    const double scale = M::overlay ? (double)d3_rf<M>(kFloats + 4) : 256.0;
    const double zero = M::overlay ? (double)d3_rf<M>(kFloats + 8) : 0.0;
    uint32_t b = 0;
    if (__builtin_fabs(bias) >= least) b = cut(bias, -4096.0, scale) & 0x1FFF;
    const uint32_t lo = lowest < zero ? 0 : cut(lowest, 0.0, scale);
    const uint32_t hi = highest < zero ? 3072 : cut(highest, 0.0, scale);
    const uint32_t mini = M::r32((uint32_t)ctx->gpr[1] + 0x74) ? 4u : M::r8(state + 0xB);
    M::w32(at + 36, m + 0x1A14);
    M::w32(at + 40, b | mini << 16 | 0x2000u | (uint32_t)M::r8(state + 0xC) << 24);
    M::w32(at + 44, m + 0x1A08);
    M::w32(at + 48, (uint32_t)M::r8(state + 8) | (uint32_t)M::r8(state + 9) << 8 | (uint32_t)M::r8(state + 0xA) << 16 |
                        (M::r32(tex + 0x3C) & 0xFF) << 12 | 0x60000000u | ((M::r32(tex + 0x4C) >> 11 & 1) ? 7u << 20 : 0));
    M::w32(at + 52, m + 0x1A0C);
    M::w32(at + 56, 0x80000000u | lo << 19 | hi << 7 | (uint32_t)M::r8(state + 0xD) << 4);
    M::w32(c + gcm::kCurrent, at + 60);
    ctx->gpr[3] = c;
}
template void d3_SetSampler<MemDirect>(ppu_context*);
template void d3_SetSampler<MemOverlay>(ppu_context*);
