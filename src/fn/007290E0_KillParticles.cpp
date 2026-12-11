// D3FN 007290E0 KillParticles ret=r3,f1 depth=3
// FParticleSpriteEmitterInstance::KillParticles(): particles past the end of their life go to the end of the list.
// Fetching the next passes' lines early was tried here, over cold memory: no gain.
// A virtual slot, so it hands back what the original leaves: the count, or the events' +8, before the loop; else what the
// last particle looked at leaves (its place times the stride and its time, or the moved index's end and the event's f1).
#include "d3/particle.h"

template <class M> void d3_KillParticles(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[3];
    int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) {
        ctx->gpr[3] = (uint32_t)count;
        return;
    }
    const uint32_t lod = M::r32(inst + kInstLod);
    const uint64_t sp = ctx->gpr[1];
    uint32_t events = 0;
    if (M::r32(lod + 0x5C)) {
        ctx->gpr[1] = sp - 0xB0;
        ctx->gpr[3] = inst;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(inst) + 0x50)));
        ctx->gpr[1] = sp;
        events = (uint32_t)ctx->gpr[3];
        if (events && !M::r32(events + 8)) events = 0;
        count = (int32_t)M::r32(inst + kInstCount);
    }
    uint32_t stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
    uint32_t indices = M::r32(inst + kInstIndices);
    if (count <= 0) {
        ctx->gpr[3] = events ? M::r32(events + 8) : 0;
        return;
    }
    const float end_of_life = d3_rf<M>(0x0008C3F0);     // 1
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint16_t place = M::r16(indices + (uint32_t)i * 2);
        const uint32_t p = data + stride * place;
        if (d3_rf<M>(p + kPRelativeTime) <= end_of_life) {
            ctx->gpr[3] = (uint64_t)((int64_t)place * (int32_t)stride);
            ctx->fpr[1] = d3_rf<M>(p + kPRelativeTime);
            continue;
        }
        if (events) {
            const uint32_t module = M::r32(lod + 0x5C);
            ctx->gpr[1] = sp - 0xB0;
            ctx->gpr[3] = module;
            ctx->gpr[4] = inst;
            ctx->gpr[5] = events;
            ctx->gpr[6] = p;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(module) + 0x19C)));
            ctx->gpr[1] = sp;
            stride = M::r32(inst + kInstStride);        // what the event's code may have changed
            data = M::r32(inst + kInstData);
            indices = M::r32(inst + kInstIndices);
            count = (int32_t)M::r32(inst + kInstCount);
        }
        const uint16_t end = M::r16(indices + (uint32_t)count * 2 - 2);
        M::w16(indices + (uint32_t)i * 2, end);
        const int32_t left = (int32_t)M::r32(inst + kInstCount);
        M::w32(inst + kInstCount, (uint32_t)(left - 1));
        M::w16(M::r32(inst + kInstIndices) + (uint32_t)left * 2 - 2, place);
        count = left - 1;
        ctx->gpr[3] = (uint32_t)(M::r32(inst + kInstIndices) + (uint32_t)left * 2);
        if (!events) ctx->fpr[1] = d3_rf<M>(p + kPRelativeTime);
    }
}
template void d3_KillParticles<MemDirect>(ppu_context*);
template void d3_KillParticles<MemOverlay>(ppu_context*);
