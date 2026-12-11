// D3FN 013B4BE8 MeshFadeShaderParameters ret=r3,f1 depth=2
// Sets a mesh draw's vertex shader constants: (parameters, shader, transforms, view, proxy). The local-to-world matrix
// with the view's pre-translation added to its last row, the next 64 bytes of the transforms, 32 bytes of the proxy,
// and two fade factors from the distance between the view origin and the proxy's bounding box. Each parameter is
// { offset, bytes } in u16; what the shader does not use has 0 bytes. A pointer target, so r3 and f1 are handed back
// as the original leaves them: f1 the first translation sum (x), or with a fade the second fade, unless a slow
// 008B4D64 call changed it; r3 0 without a fade, else 008B4D64's r3 (the GCM context word when it had room).
// D3ALSO 008B4D64 00018EF0 00E9740C
#include "d3/vertex_constants.h"
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;

// fsel's test: the double difference of two floats, not below zero (a NaN is false).
inline bool not_below(float a, float b) { return (double)a - (double)b >= 0.0; }
}  // namespace

template <class M> void d3_MeshFadeShaderParameters(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], shader = (uint32_t)ctx->gpr[4], xf = (uint32_t)ctx->gpr[5];
    const uint32_t view = (uint32_t)ctx->gpr[6], proxy = (uint32_t)ctx->gpr[7];
    const uint64_t entry = ctx->gpr[1], sp = entry - 0x130;
    const uint32_t f = (uint32_t)sp;
    ctx->gpr[1] = sp;
    // 00018EF0, called before each parameter while the shader's flag word has its top bit clear, only returns.
    const auto send = [&](uint32_t offset, uint32_t bytes, uint32_t data) {
        ctx->gpr[3] = M::r32(shader + 0x2C);
        ctx->gpr[4] = 0;
        ctx->gpr[5] = offset;
        ctx->gpr[6] = bytes;
        ctx->gpr[7] = data;
        if (vertex_constants::set<M>(ctx)) {
            ctx->gpr[3] = M::r32(gcm::kContext);  // 008B4D64 -> 00E1EFD4 with room hands back the context it was given
            return;
        }
        ctx->gpr[8] = ~0ull;
        D3_CALL(M, ctx, 008B4D64);
    };
    const auto parameter = [&](uint32_t at, uint32_t data, uint32_t most) {
        const uint32_t n = M::r16(self + at + 2);
        if (n) send(M::r16(self + at), n < most ? n : most, data);
    };

    // The local-to-world matrix, its translation moved by the view's pre-translation.
    for (uint32_t k = 0; k < 12; k++) M::w32(f + 0x70 + 4 * k, M::r32(xf + 4 * k));
    const float tx = d3_rf<M>(xf + 0x30) + d3_rf<M>(view + 0x250);
    d3_wf<M>(f + 0xA0, tx);
    d3_wf<M>(f + 0xA4, d3_rf<M>(xf + 0x34) + d3_rf<M>(view + 0x254));
    d3_wf<M>(f + 0xA8, d3_rf<M>(xf + 0x38) + d3_rf<M>(view + 0x258));
    M::w32(f + 0xAC, M::r32(xf + 0x3C));
    ctx->fpr[1] = (double)tx;  // the original's f1 here; the fast sends keep it
    parameter(4, f + 0x70, 64);
    parameter(8, xf + 0x40, 64);
    parameter(0xC, proxy + 0x20, 64);
    if (!M::r16(self + 0x16)) {
        ctx->gpr[3] = 0;  // the original's test of the fade parameter's size
        ctx->gpr[1] = entry;
        return;
    }

    // The proxy's box (origin and extent), and the view origin's squared distance to it (0 inside, as the constant).
    const float ox = d3_rf<M>(proxy + 0), ex = d3_rf<M>(proxy + 0xC);
    const float oy = d3_rf<M>(proxy + 4), ey = d3_rf<M>(proxy + 0x10);
    const float oz = d3_rf<M>(proxy + 8), ez = d3_rf<M>(proxy + 0x14);
    const float lox = ox - ex, hix = ox + ex, loy = oy - ey, hiy = oy + ey, loz = oz - ez, hiz = oz + ez;
    const float vx = d3_rf<M>(view + 0x370), vy = d3_rf<M>(view + 0x374), vz = d3_rf<M>(view + 0x378);
    const float c0 = d3_rf<M>(0x013B4BD8);
    float d = c0;
    if (!(vx >= lox)) {
        const float t = vx - lox;
        d = t * t;
    } else if (!(vx <= hix)) {
        const float t = vx - hix;
        d = t * t;
    }
    if (!(vy >= loy)) {
        const float t = vy - loy;
        d = fma1(t, t, d);
    } else if (!(vy <= hiy)) {
        const float t = vy - hiy;
        d = fma1(t, t, d);
    }
    if (!(vz >= loz)) {
        const float t = vz - loz;
        d = fma1(t, t, d);
    } else if (!(vz <= hiz)) {
        const float t = vz - hiz;
        d = fma1(t, t, d);
    }
    const float dist = sqrtf(d);

    // Two fades: (distance * the view's scale - start) / (end - start), each held between c0 and c1; the second scaled.
    const float c1 = d3_rf<M>(0x013B4BDC), c2 = d3_rf<M>(0x013B4BE0), c3 = d3_rf<M>(0x013B4BE4);
    const float scale = d3_rf<M>(view + 0x4F0);
    const float s0 = d3_rf<M>(proxy + 0x60), e0 = d3_rf<M>(proxy + 0x64);
    const float s1 = d3_rf<M>(proxy + 0x68), e1 = d3_rf<M>(proxy + 0x6C);
    const float a = fma1(dist, scale, -s1) / (e1 - s1);
    const float b = fma1(dist, scale, -s0) / (e0 - s0);
    float ra = not_below(a, c1) ? c1 : a;
    ra = not_below(a, c0) ? ra : c0;
    float rb = not_below(b, c1) ? c1 : b;
    rb = not_below(b, c0) ? rb : c0;
    ra = ra * c2;
    ra = ra * c3;
    d3_wf<M>(f + 0xB0, rb);
    d3_wf<M>(f + 0xB4, ra);
    ctx->fpr[1] = (double)ra;
    parameter(0x14, f + 0xB0, 8);
    ctx->gpr[1] = entry;
}
template void d3_MeshFadeShaderParameters<MemDirect>(ppu_context*);
template void d3_MeshFadeShaderParameters<MemOverlay>(ppu_context*);
