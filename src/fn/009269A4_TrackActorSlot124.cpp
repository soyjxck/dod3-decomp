// D3FN 009269A4 TrackActorSlot124 ret=r3 depth=2 state=wip
// USqex03MatineeInterpTrack_RtpeBasePosture slot 0x508: its actor's (0x420) virtual 0x124 called on it, the result
// returned; 0 without an actor.
#include "cpu/decomp.h"

template <class M> void d3_TrackActorSlot124(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x420);
    if (!o) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(o) + 0x124));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = o;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_TrackActorSlot124<MemDirect>(ppu_context*);
template void d3_TrackActorSlot124<MemOverlay>(ppu_context*);
