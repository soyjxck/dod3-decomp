// D3FN 007A1A10 LifetimeSpawn ret=f1 depth=2
// UParticleModuleLifetime::Spawn (module, owner, f1 = spawn time): the new particle (index ActiveParticles (0xD4) in
// the indices (0x44), stride 0xD0 into the data at 0x40) gets OneOverMaxLifetime (0x1C) from the Lifetime distribution
// (0x44, through 00108DC0 at the owner's time 0xE4 with its component at 8): 1 / (max + 1 / old) when the old is above
// 0 (the constant at 00089B90), else 1 / max when max is above 0, else 0; RelativeTime (0xC) = spawn time times it.
// The steps (fdivs, fsel on double differences) as the lifted code computes them. f1 is left with OneOverMaxLifetime and
// f2 with RelativeTime, as the original leaves them (a virtual slot: its callers are not all known).
// D3ALSO 00108DC0
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_LifetimeSpawn(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t m = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const double t = ctx->fpr[1];
    const uint32_t ap = M::r32(o + 0xD4) << 1;
    const uint32_t idx = M::r16(M::r32(o + 0x44) + (uint32_t)(int32_t)ap);
    const uint32_t part = M::r32(o + 0x40) + idx * M::r32(o + 0xD0);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[3] = m + 0x44;
    ctx->gpr[4] = part;
    ctx->gpr[5] = M::r32(o + 8);
    ctx->gpr[6] = 0;
    ctx->fpr[1] = (double)d3_rf<M>(o + 0xE4);
    D3_CALL(M, ctx, 00108DC0);
    ctx->gpr[1] = sp;
    const double mx = ctx->fpr[1], zero = (double)d3_rf<M>(0x00089B90), one = (double)d3_rf<M>(0x00089B94);
    const double old = (double)d3_rf<M>(part + 0x1C);
    const double from_max = zero - mx >= 0.0 ? zero : divs(one, mx);
    const double r = zero - old >= 0.0 ? from_max : divs(one, adds(mx, divs(one, old)));
    const double rel = muls(t, r);
    d3_wf<M>(part + 0x1C, (float)r);
    d3_wf<M>(part + 0xC, (float)rel);
    ctx->fpr[1] = r;
    ctx->fpr[2] = rel;
}
template void d3_LifetimeSpawn<MemDirect>(ppu_context*);
template void d3_LifetimeSpawn<MemOverlay>(ppu_context*);
