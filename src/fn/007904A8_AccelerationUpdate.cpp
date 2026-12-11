// D3FN 007904A8 AccelerationUpdate ret=r3,v2 depth=1
// UParticleModuleAcceleration::Update(Owner, Offset, DeltaTime): every particle's velocity, and its base velocity, by its
// own acceleration. One that is kept in world space while the emitter is in local space goes to the lifted body.
#include "d3/gcm.h"
#include "d3/particle.h"
D3_LIFTED_DECL(007904A8);

template <class M> void d3_AccelerationUpdate(ppu_context* ctx)
{
    const uint32_t module = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4], at = (uint32_t)ctx->gpr[5];
    if (!inst) return;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    // A virtual slot, so hand back the original's r3 and v2: r3 is the module when there is no instance, else the count
    // as loaded, or -1 once the countdown has run; v2 is the caller's unless a particle moved, then the last base
    // velocity z it stored, in all four words.
    if (count <= 0) { ctx->gpr[3] = (uint32_t)count; return; }
    const uint32_t data = M::r32(inst + kInstData);
    if (!data) { ctx->gpr[3] = (uint32_t)count; return; }
    const uint32_t indices = M::r32(inst + kInstIndices);
    if (!indices) { ctx->gpr[3] = (uint32_t)count; return; }
    if ((M::r32(module + 0x44) >> 31) && (M::r32(M::r32(M::r32(inst + kInstLod) + 0x44) + 0x50) >> 29 & 1))
        return D3_LIFTED(M, ctx, 007904A8);
    const uint32_t stride = M::r32(inst + kInstStride);
    if ((data | stride | at) & 3) return D3_LIFTED(M, ctx, 007904A8);       // (the vector loads of a word that is not aligned)
    const d3p_v4 dt = d3p_set1((float)ctx->fpr[1]);
    uint8_t lastz[4];
    bool moved = false;
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) continue;
        const d3p_v4 a = d3p_ld3<M>(p + at);
        d3p_st3<M>(p + kPVelocity, d3p_fixnan(d3p_madd(a, dt, d3p_ld3<M>(p + kPVelocity))));
        const d3p_v4 again = d3p_ld3<M>(p + at);            // (it may lie anywhere in the particle)
        d3p_st3<M>(p + kPBaseVelocity, d3p_fixnan(d3p_madd(again, dt, d3p_ld3<M>(p + kPBaseVelocity))));
        M::rd(p + kPBaseVelocity + 8, lastz, 4);
        moved = true;
    }
    ctx->gpr[3] = ~0ull;
    if (moved)
        for (int k = 0; k < 4; k++) memcpy((uint8_t*)&ctx->vr[2] + k * 4, lastz, 4);
}
template void d3_AccelerationUpdate<MemDirect>(ppu_context*);
template void d3_AccelerationUpdate<MemOverlay>(ppu_context*);
