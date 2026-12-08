// D3FN 002E0974 ActorAcceptsHit ret=r3 depth=2 state=wip
// AActor slot 0x1B4 (165 classes) (actor, other, instigator, flags): with bit 23 of the actor's 0xAC set, flags 0x80
// decides. Else 0 without flags 0x10; with 0x20, 1 when the top bit of 0xB4 is set, or bit 0 of 0xB0 and bit 26 of the
// other's 0x12C are; else 1 without 0x40, 0 without an instigator, otherwise 002D7018 (instigator, actor, other) decides.
// D3ALSO 002D7018
#include "cpu/decomp.h"

template <class M> void d3_ActorAcceptsHit(ppu_context* ctx)
{
    const uint32_t actor = (uint32_t)ctx->gpr[3], other = (uint32_t)ctx->gpr[4], inst = (uint32_t)ctx->gpr[5];
    const uint32_t flags = (uint32_t)ctx->gpr[6];
    if (M::r32(actor + 0xAC) >> 23 & 1) {
        ctx->gpr[3] = flags & 0x80 ? 1 : 0;
        return;
    }
    if (!(flags & 0x10)) {
        ctx->gpr[3] = 0;
        return;
    }
    if (flags & 0x20) {
        ctx->gpr[3] = M::r32(actor + 0xB4) >> 31 || ((M::r32(actor + 0xB0) & 1) && (M::r32(other + 0x12C) >> 26 & 1)) ? 1 : 0;
        return;
    }
    if (!(flags & 0x40)) {
        ctx->gpr[3] = 1;
        return;
    }
    if (!inst) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = inst;
    ctx->gpr[4] = actor;
    ctx->gpr[5] = other;
    ctx->gpr[6] = 0x40;
    ctx->gpr[7] = 0;
    D3_CALL(M, ctx, 002D7018);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] ? 1 : 0;
}
template void d3_ActorAcceptsHit<MemDirect>(ppu_context*);
template void d3_ActorAcceptsHit<MemOverlay>(ppu_context*);
