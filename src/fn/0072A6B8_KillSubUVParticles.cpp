// D3FN 0072A6B8 KillSubUVParticles ret=r3,f1 depth=3
// A SubUV emitter's KillParticles(): as 007290E0, and what a dead particle keeps of its picture is cleared.
// A virtual slot, so it hands back what the original leaves: the count, or the events' +8, before the loop; else what the
// last particle looked at leaves (its place times the stride and its time, or the count less one and the event's f1).
#include "d3/particle.h"

template <class M> void d3_KillSubUVParticles(ppu_context* ctx)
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
        ctx->gpr[1] = sp - 0xC0;
        ctx->gpr[3] = inst;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(inst) + 0x50)));
        ctx->gpr[1] = sp;
        events = (uint32_t)ctx->gpr[3];
        if (events && !M::r32(events + 8)) events = 0;
        count = (int32_t)M::r32(inst + kInstCount);
    }
    uint32_t stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData), indices = M::r32(inst + kInstIndices);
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
        M::fill(p + M::r32(inst + 0xC8), 0, 20);
        if (events) {
            const uint32_t module = M::r32(lod + 0x5C);
            ctx->gpr[1] = sp - 0xC0;
            ctx->gpr[3] = module;
            ctx->gpr[4] = inst;
            ctx->gpr[5] = events;
            ctx->gpr[6] = p;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(module) + 0x19C)));
            ctx->gpr[1] = sp;
            stride = M::r32(inst + kInstStride);        // what the event's code may have changed
            data = M::r32(inst + kInstData);
            indices = M::r32(inst + kInstIndices);
        }
        const int32_t now = (int32_t)M::r32(inst + kInstCount);
        M::w16(indices + (uint32_t)i * 2, M::r16(indices + (uint32_t)now * 2 - 2));
        M::w32(inst + kInstCount, (uint32_t)(now - 1));
        M::w16(indices + (uint32_t)now * 2 - 2, place);
        ctx->gpr[3] = (uint64_t)(uint32_t)now - 1;
        if (!events) ctx->fpr[1] = d3_rf<M>(p + kPRelativeTime);
    }
}
template void d3_KillSubUVParticles<MemDirect>(ppu_context*);
template void d3_KillSubUVParticles<MemOverlay>(ppu_context*);
