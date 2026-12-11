// D3FN 007B2EC0 SizeMultiplyLifeUpdate ret=r3,f1 depth=3
// UParticleModuleSizeMultiplyLife::Update(this, owner, offset, DeltaTime): every live particle's size times a vector of
// its age, out of a table. One axis or two, or a distribution object, are left to the lifted body.
#include "d3/particle.h"

void func_007B2EC0_lifted(ppu_context*);

template <class M> void d3_SizeMultiplyLifeUpdate(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4];
    if (!inst) return;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    // A virtual slot, so hand back the original's r3 and f1: r3 is this when there is no instance, else the last word
    // it loaded (the count, the particles, the indices), or the distribution its table check returned; f1 is the
    // DeltaTime passed in unless a particle was sized, then the last size z it stored.
    if (count <= 0) { ctx->gpr[3] = (uint32_t)count; return; }
    const uint32_t data = M::r32(inst + kInstData);
    if (!data) { ctx->gpr[3] = 0; return; }
    const uint32_t indices = M::r32(inst + kInstIndices);
    if (!indices) { ctx->gpr[3] = 0; return; }
    const uint32_t dist = self + 0x44;
    if (M::r32(self + 0x60) >> 29 != 7 || !d3p_has_table<M>(dist)) {
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x007B2EC0u);
        else {
            func_007B2EC0_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint32_t stride = M::r32(inst + kInstStride);
    d3p_table t;
    bool loaded = false;
    float lastz = 0.0f;
    bool sized = false;
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) continue;
        if (!loaded) {
            loaded = true;
            d3p_load<M>(t, dist);
        }
        const d3p_spot s = d3p_find(t, d3_rf<M>(p + kPRelativeTime));
        const d3p_v4 a = d3p_ld3<M>(s.a);
        const d3p_v4 v = d3p_madds(d3p_set1(s.frac), d3p_sub(d3p_ld3<M>(s.b), a), a);
        d3p_st3<M>(p + kPSize, d3p_mul(d3p_ld3<M>(p + kPSize), v));
        lastz = d3_rf<M>(p + kPSize + 8);
        sized = true;
    }
    ctx->gpr[3] = dist;
    if (sized) ctx->fpr[1] = (double)lastz;
}
template void d3_SizeMultiplyLifeUpdate<MemDirect>(ppu_context*);
template void d3_SizeMultiplyLifeUpdate<MemOverlay>(ppu_context*);
