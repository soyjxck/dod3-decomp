// D3FN 00727550 EmitterSpawn ret=f1 unused=r3 depth=5
// FParticleEmitterInstance::Spawn(DeltaTime): how many particles are due, makes them, and gives back the fraction of one
// that is left over. Here only the common call in which none is due, which writes nothing: the rate out of two tables
// (00108DC0, 00105B78) and no burst that is due (00726300). Anything else is left to the lifted body, from the start.
// r3 stays unused=: with none due the original leaves 2 (the detail mode) when the rate is not above 0, else the template
// (+4); nothing_due does not hand back which of the two it was.
#include "d3/gcm.h"
#include "d3/particle.h"
D3_LIFTED_DECL(00727550);

namespace {
enum : uint32_t {
    kDetail = 0x01A12D8C,         // the detail mode; 2: all of it
    kZero = 0x00727544,           // 0.0f, beside the code
    kSpawnFraction = 0xDC, kTime = 0xE4, kMax = 0xD8, kFired = 0x110,
    lIndex = 0x3C, lSpawn = 0x58, lEvents = 0x5C, lSpawning = 0x60,
    sRate = 72, sRateScale = 100, sBursts = 0x84,
};

// FRawDistributionFloat::GetValue of a plain table
template <class M> inline bool plain_table(uint32_t d) { return M::r32(d + kRawDistribution) == 0 && M::r8(d + kRawOp) == 1; }
template <class M> inline float table_value(uint32_t d, float time)
{
    d3p_table t;
    d3p_load<M>(t, d);
    const d3p_spot s = d3p_find(t, time);
    const float a = d3_rf<M>(s.a);
    return d3p_fmadds(s.frac, d3_rf<M>(s.b) - a, a);
}
template <class M> inline bool nothing_due(uint32_t self, float dt, float& left)
{
    if (M::r32(kDetail) != 2) return false;
    const uint32_t lod = M::r32(self + kInstLod);
    const int32_t modules = (int32_t)M::r32(lod + lSpawning + 4);
    for (int32_t i = 0; i < modules; i++) {                  // modules with a word in how many are made
        const uint32_t m = M::r32(M::r32(lod + lSpawning) + (uint32_t)i * 4);
        if (m && (M::r32(m + kModFlags) >> 25 & 1)) return false;
    }
    const uint32_t spawn = M::r32(lod + lSpawn);
    if (!plain_table<M>(spawn + sRateScale) || !plain_table<M>(spawn + sRate)) return false;
    if (M::r32(M::r32(M::r32(self) + 0x60)) != 0x00726300) return false;
    const float time = d3_rf<M>(self + kTime);
    const int32_t bursts = (int32_t)M::r32(spawn + sBursts + 4);
    if (bursts > 0) {
        const int32_t level = (int32_t)M::r32(lod + lIndex);
        if (level < (int32_t)M::r32(self + kFired + 4)) {
            const uint32_t fired = M::r32(self + kFired) + (uint32_t)level * 12;
            for (int32_t i = 0; i < bursts && i < (int32_t)M::r32(fired + 4); i++)
                if (!M::r32(M::r32(fired) + (uint32_t)i * 4) && !(time < d3_rf<M>(M::r32(spawn + sBursts) + (uint32_t)i * 12 + 8))) return false;
        }
    }
    const float scale = table_value<M>(spawn + sRateScale, time);
    const float rate = d3p_fmadds(table_value<M>(spawn + sRate, time), scale, d3_rf<M>(kZero));
    left = d3_rf<M>(self + kSpawnFraction);
    if (rate != rate) return false;
    if (!(rate > 0.0f)) return true;
    left = d3p_fmadds(dt, rate, left);
    if (!(left >= 0.0f && left < 1.0f)) return false;        // some are due
    return (int32_t)M::r32(self + kInstCount) < (int32_t)M::r32(self + kMax) && M::r32(lod + lEvents) == 0;
}
}  // namespace

template <class M> void d3_EmitterSpawn(ppu_context* ctx)
{
    float left;
    if (!nothing_due<M>((uint32_t)ctx->gpr[3], (float)ctx->fpr[1], left)) return D3_LIFTED(M, ctx, 00727550);
    ctx->fpr[1] = left;
}
template void d3_EmitterSpawn<MemDirect>(ppu_context*);
template void d3_EmitterSpawn<MemOverlay>(ppu_context*);
