// D3FN 0051223C PawnAcceptsActor ret=r3 depth=2 state=wip
// APawn slot 0x1B4 (pawn, component, actor, flags): without flag 1, 0 unless bit 0x200000 of 0x200 and flag 0x10; then
// 1 without flag 0x40, else with an actor what 002D7018 (actor, pawn, component) says, else 0.
// D3ALSO 002D7018
#include "cpu/decomp.h"

template <class M> void d3_PawnAcceptsActor(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], comp = (uint32_t)ctx->gpr[4], actor = (uint32_t)ctx->gpr[5];
    const uint32_t fl = (uint32_t)ctx->gpr[6];
    if (!(fl & 1) && (!(M::r32(p + 0x200) >> 21 & 1) || !(fl & 0x10))) {
        ctx->gpr[3] = 0;
        return;
    }
    if (!(fl & 0x40)) {
        ctx->gpr[3] = 1;
        return;
    }
    if (!actor) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = actor;
    ctx->gpr[4] = p;
    ctx->gpr[5] = comp;
    D3_CALL(M, ctx, 002D7018);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] ? 1 : 0;
}
template void d3_PawnAcceptsActor<MemDirect>(ppu_context*);
template void d3_PawnAcceptsActor<MemOverlay>(ppu_context*);
