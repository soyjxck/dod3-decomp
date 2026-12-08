// D3FN 00E62694 SoundEnvelope ret=f1 state=wip
// A sound parameter's value along its envelope: (envelope). Shape byte at 0x21: 0 the value at 4; 1..4 from the value
// at 0x18 or 8 by |end - start| (8, 0x18) times a curve of the elapsed share t = (now - start) / now (words 0x14, 0x10):
// g(x) = (1 - x^2)^3 (00E62818), and 1: 1 - g(t) from 0x18, 2: 1 - g(1 - t) from 8, 3: g(1 - t) from 0x18, 4: g(t)
// from 8 (00E62838, 00E628A0, 00E62868, 00E628D4). Other shapes: the value at 4.
// D3ALSO 00E62838 00E62868 00E628A0 00E628D4 00E62818
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
enum : uint32_t { kOne = 0x0008C3F0 };
// 00E62818: (1 - x^2)^3, the first step fused (fnmsubs).
inline float curve(float x, float one)
{
    const float u = -fma1(x, x, -one);
    return u * u * u;
}
}  // namespace

template <class M> void d3_SoundEnvelope(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint32_t shape = M::r8(self + 0x21);
    float r = d3_rf<M>(self + 4);
    if (shape >= 1 && shape <= 4) {
        const uint32_t now = M::r32(self + 0x14), start = M::r32(self + 0x10);
        const float span = fabsf(d3_rf<M>(self + 8) - d3_rf<M>(self + 0x18));
        const float t = (float)(double)(uint64_t)(uint32_t)(now - start) / (float)(double)(uint64_t)now;
        const float one = d3_rf<M>(kOne);
        float c;
        uint32_t from;
        switch (shape) {
        case 1: c = one - curve(t, one); from = 0x18; break;
        case 2: c = one - curve(one - t, one); from = 8; break;
        case 3: c = curve(one - t, one); from = 0x18; break;
        default: c = curve(t, one); from = 8; break;
        }
        r = fma1(c, span, d3_rf<M>(self + from));
    }
    ctx->fpr[1] = (double)r;
}
template void d3_SoundEnvelope<MemDirect>(ppu_context*);
template void d3_SoundEnvelope<MemOverlay>(ppu_context*);
