// D3FN 00728F74 EmitterSpawnAllowed ret=r3,f1
// (instance): 1 with no component (4); 0 when the template's count (0x10 -> 0x44 -> 0x5C) is 0, or when the time at
// 0xE0 is below the rate at 0x128 times that count (NaN too); else 1 unless the active count at 0xD4 is above 0.
// f1 is left with the rate times the count when the count is not 0, else untouched, as the original leaves it.
#include "cpu/decomp.h"

template <class M> void d3_EmitterSpawnAllowed(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!M::r32(s + 4)) {
        ctx->gpr[3] = 1;
        return;
    }
    const int32_t n = (int32_t)M::r32(M::r32(M::r32(s + 0x10) + 0x44) + 0x5C);
    if (!n) {
        ctx->gpr[3] = 0;
        return;
    }
    const float lim = d3_rf<M>(s + 0x128) * (float)(double)(int64_t)n;
    ctx->fpr[1] = lim;
    if (!(d3_rf<M>(s + 0xE0) >= lim)) {
        ctx->gpr[3] = 0;
        return;
    }
    ctx->gpr[3] = (int32_t)M::r32(s + 0xD4) > 0 ? 0 : 1;
}
template void d3_EmitterSpawnAllowed<MemDirect>(ppu_context*);
template void d3_EmitterSpawnAllowed<MemOverlay>(ppu_context*);
