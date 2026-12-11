// D3FN 002DE7E4 ActorProcessEvent ret=r3 depth=2
// AActor::ProcessEvent (slot 0x100 of AActor and 224 more classes) (actor, function, parms, result): passed on to
// UObject's (000D0160) when the world (0199B880) has begun play (00645288, done in place) or the actor is a class
// default object (0x200 of its flags at 8), and not while garbage is collected (019AD638).
// r3 is left as the original leaves it: 0 when it does not pass on, the nonzero word at 019AD638 while garbage is
// collected, else UObject's r3.
// D3ALSO 000D0160
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_ActorProcessEvent(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(0x0199B880);
    bool go = false;
    if (w) {
        const uint32_t l = M::r32(w + 0x50);
        if (l && M::r32(l + 0x40)) {
            const uint32_t info = world_info<M>(w);
            go = info && (M::r32(info + 0x330) >> 23 & 1);
        }
    }
    if (!go && !(M::r32(a + 0xC) & 0x200)) {
        ctx->gpr[3] = 0;
        return;
    }
    if (const uint32_t gc = M::r32(0x019AD638)) {
        ctx->gpr[3] = gc;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    D3_CALL(M, ctx, 000D0160);
    ctx->gpr[1] = sp;
}
template void d3_ActorProcessEvent<MemDirect>(ppu_context*);
template void d3_ActorProcessEvent<MemOverlay>(ppu_context*);
