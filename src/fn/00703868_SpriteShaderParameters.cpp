// D3FN 00703868 SpriteShaderParameters ret=none unused=r3,f1 depth=2
// Sets the vertex shader constants of a particle sprite draw: (parameters, shader, vertex factory, view). Each parameter
// is { offset, bytes } in u16; what the shader does not use has 0 bytes. The camera's axes come from the view, or from
// the locked axes of the emitter.
// r3, f1 stay unused=: r3 is 00E1EFD4's (vertex_constants.h stands in for it), f1 in mode 2 the inner block's 1 / sqrt.
// D3ALSO 008B4D64 00018EF0
#include "d3/vertex_constants.h"
#include "d3/vec3_exact.h"

namespace {
using d3v::V3;
using d3v::fma1;

inline float flip(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    u ^= 0x80000000u;
    memcpy(&f, &u, 4);
    return f;
}
// Three Newton steps from the estimate of 1 / sqrt(m), as the compiler fused them.
inline float inverse_root(float m, float half, float one)
{
    const double e = 1.0 / sqrt((double)m);
    float a = (float)((double)m * e), b = (float)((double)half * e);
    a = (float)-fma((double)a, e, -(double)one);
    float g = (float)fma((double)a, (double)b, e);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    g = fma1(a, b, g);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    return fma1(a, b, g);
}
template <class M> inline void put4(uint32_t to, float x, float y, float z, uint32_t w)
{
    d3_wf<M>(to, x);
    d3_wf<M>(to + 4, y);
    d3_wf<M>(to + 8, z);
    M::w32(to + 12, w);
}
}  // namespace

template <class M> void d3_SpriteShaderParameters(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], shader = (uint32_t)ctx->gpr[4], factory = (uint32_t)ctx->gpr[5], view = (uint32_t)ctx->gpr[6];
    const uint64_t entry = ctx->gpr[1], sp = entry - 0x1A0;
    const uint32_t f = (uint32_t)sp;
    ctx->gpr[1] = sp;
    const float zero = d3_rf<M>(0x003A9A80), one = d3_rf<M>(0x003A9A84);
    const uint32_t k1 = 0x3F800000u;
    const auto send = [&](uint32_t offset, uint32_t bytes, uint32_t data) {
        ctx->gpr[3] = M::r32(shader + 0x2C);
        ctx->gpr[4] = 0;
        ctx->gpr[5] = offset;
        ctx->gpr[6] = bytes;
        ctx->gpr[7] = data;
        if (vertex_constants::set<M>(ctx)) return;
        ctx->gpr[8] = ~0ull;
        D3_CALL(M, ctx, 008B4D64);
    };
    const auto parameter = [&](uint32_t at, uint32_t data, uint32_t most) {
        const uint32_t n = M::r16(self + at + 2);
        if (n) send(M::r16(self + at), n < most ? n : most, data);
    };

    for (uint32_t k = 0; k < 8; k++) M::w32(f + 0x80 + 4 * k, k == 3 || k == 7 ? k1 : 0);
    for (uint32_t k = 0; k < 4; k++) M::w32(f + 0x124 + 4 * k, 0);
    const V3 origin = d3v::rd3<M>(view + 0x250), shift = d3v::rd3<M>(view + 0x370);
    put4<M>(f + 0x70, shift.x + origin.x, shift.y + origin.y, shift.z + origin.z, 0);
    parameter(4, f + 0x70, 16);

    const uint32_t lock = M::r8(factory + 0x1C5);
    if (!lock) {
        const float tiny = d3_rf<M>(0x003A9A88), half = d3_rf<M>(0x003A9A8C);
        for (int row = 0; row < 2; row++) {
            const V3 v = d3v::rd3<M>(view + 0x330 + 0x10 * row);
            const float m = fma1(v.z, v.z, fma1(v.x, v.x, v.y * v.y));
            const float g = inverse_root(m, half, one);
            const bool none = (double)tiny - (double)m >= 0.0;
            const float w = none ? one : zero;
            uint32_t wb;
            const float nw = flip(w);
            memcpy(&wb, &nw, 4);
            put4<M>(f + 0x90 - 0x10 * row, flip(none ? zero : v.x * g), flip(none ? zero : v.y * g), flip(none ? zero : v.z * g), wb);
        }
        M::w32(f + (M::r8(factory + 0x1C4) == 2 ? 0x12C : 0x128), k1);
    } else if (lock >= 7 && lock <= 9) {
        const V3 a = d3v::rd3<M>(factory + 0x1C8), b = d3v::rd3<M>(factory + 0x1D4);
        put4<M>(f + 0xC0, a.x, a.y, a.z, lock == 9 ? 0 : k1);
        put4<M>(f + 0xD0, b.x, b.y, b.z, lock == 9 ? 0xBF800000u : 0);
        if (lock == 9) M::w32(f + 0x124, k1);
        parameter(0x1C, f + 0xC0, 32);
        const int32_t rest = (int32_t)M::r16(self + 0x1E) - 32;
        if (rest > 0) send(M::r16(self + 0x1C) + 32u, rest < 32 ? (uint32_t)rest : 32u, f + 0xC0);
        M::w32(f + 0x130, k1);
    } else {
        const V3 a = d3v::rd3<M>(factory + 0x1C8), b = d3v::rd3<M>(factory + 0x1D4);
        put4<M>(f + 0x90, a.x, a.y, a.z, 0);
        put4<M>(f + 0x80, b.x, b.y, b.z, 0);
        M::w32(f + 0x128, k1);
    }
    parameter(0x18, f + 0x124, 4);
    parameter(8, f + 0x80, 16);
    parameter(0xC, f + 0x90, 16);
    put4<M>(f + 0x70, (float)M::r8(factory + 0x1C4), 0.0f, 0.0f, 0);
    parameter(0x10, f + 0x70, 16);
    parameter(0x20, f + 0x128, 12);
    const uint32_t mode = M::r8(factory + 0x1C6);
    d3_wf<M>(f + 0x120, (float)mode);
    parameter(0x24, f + 0x120, 4);
    if (mode == 1 || mode == 2) {
        const V3 p = d3v::rd3<M>(factory + 0x1E0), o = d3v::rd3<M>(view + 0x250);
        put4<M>(f + 0xA0, p.x + o.x, p.y + o.y, p.z + o.z, 0);
        parameter(0x28, f + 0xA0, 16);
        if (mode == 2) {
            V3 v = d3v::rd3<M>(factory + 0x1EC);
            const float m = fma1(v.z, v.z, fma1(v.x, v.x, v.y * v.y));
            if (m != one) {
                const float tiny = d3_rf<M>(0x003A9A88), half = d3_rf<M>(0x003A9A8C);
                const float g = inverse_root(m, half, one);
                const bool some = (double)m - (double)tiny >= 0.0;
                v.x = some ? v.x * g : zero;
                v.y = some ? v.y * g : zero;
                v.z = some ? v.z * g : zero;
            }
            put4<M>(f + 0xB0, v.x, v.y, v.z, 0);
            parameter(0x2C, f + 0xB0, 16);
        }
    }
    const uint32_t platform = M::r32(0x01A12C50);
    if (platform == 1 || platform == 6) {
        for (uint32_t k = 0; k < 16; k++) M::w32(f + 0xE0 + 4 * k, k == 5 || k == 8 || k == 9 || k == 12 ? k1 : 0);
        parameter(0x30, f + 0xE0, 64);
    }
    ctx->gpr[1] = entry;
}
template void d3_SpriteShaderParameters<MemDirect>(ppu_context*);
template void d3_SpriteShaderParameters<MemOverlay>(ppu_context*);
