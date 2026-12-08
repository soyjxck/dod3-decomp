// D3FN 00992A20 PawnForwardCB ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xCBC (21 classes): its helper's (0x2B7C) slot 0x130, or 0 without a helper.
#include "cpu/decomp.h"

template <class M> void d3_PawnForwardCB(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x2B7C);
    ctx->gpr[3] = o;
    if (!o) return;
    const uint32_t code = M::r32(M::r32(M::r32(o) + 0x130));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = o;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_PawnForwardCB<MemDirect>(ppu_context*);
template void d3_PawnForwardCB<MemOverlay>(ppu_context*);
