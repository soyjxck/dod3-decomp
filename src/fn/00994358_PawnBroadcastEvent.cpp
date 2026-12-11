// D3FN 00994358 PawnBroadcastEvent ret=r3 depth=2
// ASqex03GamePawn slot 0xD0C (pawn) (21 classes): each actor of the list at 0x2B80 (count 0x2B84) gets the event
// named at 01A838C8 (000C8ED4 (actor, name, 0), then ProcessEvent: slot 0x100 (function, no parameters)).
// D3ALSO 000C8ED4
#include "cpu/decomp.h"

template <class M> void d3_PawnBroadcastEvent(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xA0);
    ctx->gpr[1] = fr;
    // r3 is left as the original leaves it: the pawn with no actors, else from the last entry, its address when it is
    // empty, or what ProcessEvent hands back
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(p + 0x2B84); i++) {
        const uint64_t at = (uint64_t)M::r32(p + 0x2B80) + (uint64_t)i * 4u;
        const uint32_t a = M::r32((uint32_t)at);
        if (!a) {
            ctx->gpr[3] = at;
            continue;
        }
        const uint32_t hi = M::r32(0x01A838C8), lo = M::r32(0x01A838CC);
        M::w32(fr + 0x38, hi);
        M::w32(fr + 0x3C, lo);
        ctx->gpr[3] = a;
        ctx->gpr[4] = (uint64_t)hi << 32 | lo;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 000C8ED4);
        const uint64_t fn = ctx->gpr[3];
        const uint32_t code = M::r32(M::r32(M::r32(a) + 0x100));
        ctx->gpr[3] = a;
        ctx->gpr[4] = fn;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = 0;
        ctx->gpr[7] = code;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_PawnBroadcastEvent<MemDirect>(ppu_context*);
template void d3_PawnBroadcastEvent<MemOverlay>(ppu_context*);
