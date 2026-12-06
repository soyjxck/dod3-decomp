// D3FN 00170340 LightSampleToSH ret=none unused=r3,v2 depth=4
// FVolumeLightingSample::ToSHVector: a sample of the precomputed light volume added to an FSHVectorRGB: two directional
// lights and an ambient one, each a direction and an RGBE colour.
#include "d3/light_volume.h"

template <class M> void d3_LightSampleToSH(ppu_context* ctx)
{
    const uint32_t sample = (uint32_t)ctx->gpr[3], to = (uint32_t)ctx->gpr[4], flag = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x740;
    ctx->gpr[3] = M::r32(0x0199B880);
    ctx->gpr[4] = 1;
    D3_CALL(M, ctx, 005E54E8);
    const uint32_t info = (uint32_t)ctx->gpr[3];
    V4 v[9];
    for (int i = 0; i < 9; i++) v[i] = v4_ld<M>(to + i * 16);
    d3_light_sample<M>(ctx, sample, flag, info, v);
    for (int i = 0; i < 9; i++) v4_st<M>(to + i * 16, v[i]);
    ctx->gpr[1] = sp;
}
template void d3_LightSampleToSH<MemDirect>(ppu_context*);
template void d3_LightSampleToSH<MemOverlay>(ppu_context*);
