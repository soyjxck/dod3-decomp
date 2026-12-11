// D3FN 007B2704 RotationRateMultiplyLifeUpdate ret=r3,f1 depth=3
// UParticleModuleRotationRateMultiplyLife::Update(this, owner, offset, DeltaTime): every live particle's rotation rate
// times a number of its age. 00108DC0 and 00105B78 (the number out of a table) are written into it; anything but one
// plain table is left to the lifted body.
#include "d3/particle.h"

void func_007B2704_lifted(ppu_context*);

template <class M> void d3_RotationRateMultiplyLifeUpdate(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4];
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) return;
    const uint32_t data = M::r32(inst + kInstData), stride = M::r32(inst + kInstStride), indices = M::r32(inst + kInstIndices);
    const uint32_t dist = self + 0x44;
    d3p_table t;
    bool loaded = false;
    // A virtual slot, so hand back the original's r3 and f1 (this and the DeltaTime when there are no particles): r3
    // from the last particle looked at, 1 (its frozen bit) or the later table entry 00105B78 read; f1 the last
    // rotation rate written, else the DeltaTime.
    uint32_t r3out = 0;
    float lastrate = 0.0f;
    bool wrote = false;
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) { r3out = 1; continue; }
        if (!loaded) {
            if (!d3p_has_table<M>(dist)) {
                if constexpr (M::overlay) dod3_ovl_call(ctx, 0x007B2704u);
                else {
                    func_007B2704_lifted(ctx);
                    dod3_drain(ctx);
                }
                return;
            }
            loaded = true;
            d3p_load<M>(t, dist);
        }
        const d3p_spot s = d3p_find(t, d3_rf<M>(p + kPRelativeTime));
        const float a = d3_rf<M>(s.a);
        const float v = d3p_fmadds(s.frac, d3_rf<M>(s.b) - a, a);
        d3_wf<M>(p + kPRotationRate, d3_rf<M>(p + kPRotationRate) * v);
        r3out = s.b;
        lastrate = d3_rf<M>(p + kPRotationRate);
        wrote = true;
    }
    ctx->gpr[3] = r3out;
    if (wrote) ctx->fpr[1] = (double)lastrate;
}
template void d3_RotationRateMultiplyLifeUpdate<MemDirect>(ppu_context*);
template void d3_RotationRateMultiplyLifeUpdate<MemOverlay>(ppu_context*);
