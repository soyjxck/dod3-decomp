// D3FN 007AC848 ParticleOrbitSpawn ret=r3,f1 depth=2
// UParticleModuleOrbit slot 0x128 (module, emitter instance, payload offset): for each active particle, last first
// (count 0xD4, u16 indices at 0x44, data 0x40 with stride 0xD0), unless its flags (0x5C) have bit 0: for each of the
// module's three distributions (at 76, 108, 140, their flag words at 0x68, 0x88, 0xA8) whose bit 30 is set, the value
// (00109080 (out in the frame, distribution, f1 = the particle's relative time 0xC, or the emitter time 0xE4 when bit 29
// is set; r6 = the instance's 8, 0, 0)) is added to the payload's vector at 0xC, 0x18 and 0x30 (PPC NaN steps).
// r3 is left as the original leaves it: by the last particle, 1 when skipped, else 0 or 00109080's r3 by the third
// distribution; f1 with the last z added. With no particles both are untouched.
// D3ALSO 00109080
#include "d3/ppc_fp.h"

template <class M> void d3_ParticleOrbitSpawn(ppu_context* ctx)
{
    const uint32_t mod = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4], off = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0x120);
    const int32_t n = (int32_t)M::r32(inst + 0xD4);
    const uint32_t data = M::r32(inst + 0x40), stride = M::r32(inst + 0xD0), indices = M::r32(inst + 0x44);
    static const uint32_t kFlags[3] = { 0x68, 0x88, 0xA8 }, kDist[3] = { 76, 108, 140 }, kTo[3] = { 0xC, 0x18, 0x30 };
    static const uint32_t kOutRel[3] = { 0x70, 0x88, 0xA0 }, kOutEmit[3] = { 0x7C, 0x94, 0xAC };
    for (int32_t i = n - 1; i >= 0; i--) {
        const uint32_t p = data + (uint32_t)M::r16(indices + (uint32_t)i * 2u) * stride;
        if (M::r32(p + 0x5C) & 1) {
            ctx->gpr[3] = 1;
            continue;
        }
        const uint32_t pay = p + off;
        for (uint32_t d = 0; d < 3; d++) {
            const uint32_t f = M::r32(mod + kFlags[d]);
            if (!(f >> 30 & 1)) {
                ctx->gpr[3] = 0;
                continue;
            }
            const bool emit = f >> 29 & 1;
            const uint32_t out = sp + (emit ? kOutEmit[d] : kOutRel[d]);
            ctx->fpr[1] = (double)(emit ? d3_rf<M>(inst + 0xE4) : d3_rf<M>(p + 0xC));
            ctx->gpr[1] = sp;
            ctx->gpr[3] = out;
            ctx->gpr[4] = mod + kDist[d];
            ctx->gpr[6] = M::r32(inst + 8);
            ctx->gpr[7] = 0;
            ctx->gpr[8] = 0;
            D3_CALL(M, ctx, 00109080);
            ctx->gpr[1] = entry;
            float v = 0;
            for (uint32_t k = 0; k < 12; k += 4) {
                v = fp::Ppc::add(d3_rf<M>(pay + kTo[d] + k), d3_rf<M>(out + k));
                d3_wf<M>(pay + kTo[d] + k, v);
            }
            ctx->fpr[1] = v;
        }
    }
}
template void d3_ParticleOrbitSpawn<MemDirect>(ppu_context*);
template void d3_ParticleOrbitSpawn<MemOverlay>(ppu_context*);
