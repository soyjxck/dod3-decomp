// D3FN 007A6508 ParticleUnitDirection ret=r3,f1
// UParticleModuleLocationPrimitiveBase slot 0x198 (5 classes) (module, -, out, stream or 0): three appSRand values
// (seed = seed * 0x0BB38435 + 0x3619636B, as floats in [1, 2), less their fctidz truncation) from the global seed
// (019BD6A0) or the stream's, the last seed stored back; each axis (x, y, z from the first, second, third) by the
// module's flags (0x44: positive 0x80000000 / 0x40000000 / 0x20000000, negative 0x10000000 / 0x08000000 /
// 0x04000000): both r * 2 - 1 (the constants at 007A64FC / 007A64F8, fmsubs), positive r, negative -r, neither the
// constant at 007A6500.
// r3 is left with the flag word read for z when its positive bit is set, else its negative bit, and f1 with the third
// value, as the original leaves them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_ParticleUnitDirection(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t m = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5], stream = (uint32_t)ctx->gpr[6];
    const uint32_t at = stream ? stream : 0x019BD6A0u;
    uint32_t seed = M::r32(at);
    double r[3];
    for (int i = 0; i < 3; i++) {
        seed = seed * 0x0BB38435u + 0x3619636Bu;
        const uint32_t bits = (seed & 0x007FFFFFu) | 0x3F800000u;
        float u;
        memcpy(&u, &bits, 4);
        r[i] = subs((double)u, single((double)f2i64((double)u)));
    }
    M::w32(at, seed);
    const double one = (double)d3_rf<M>(0x007A64F8), two = (double)d3_rf<M>(0x007A64FC);
    const double none = (double)d3_rf<M>(0x007A6500);
    for (uint32_t k = 0; k < 3; k++) {
        const uint32_t w = M::r32(m + 0x44);
        const bool pos = w >> (31 - k) & 1, neg = w >> (28 - k) & 1;
        const double v = r[k];
        const double o = pos && neg ? msubs(v, two, one) : pos ? v : neg ? -v : none;
        d3_wf<M>(out + k * 4, (float)o);
        if (k == 2) ctx->gpr[3] = pos ? w : (uint32_t)neg;
    }
    ctx->fpr[1] = r[2];
}
template void d3_ParticleUnitDirection<MemDirect>(ppu_context*);
template void d3_ParticleUnitDirection<MemOverlay>(ppu_context*);
