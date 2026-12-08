// D3FN 009929DC PawnModeIsTwo ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xCB8 (21 classes): 1 when its slot 0xCAC answers 2, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnModeIsTwo(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0xCAC));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] == 2 ? 1 : 0;
}
template void d3_PawnModeIsTwo<MemDirect>(ppu_context*);
template void d3_PawnModeIsTwo<MemOverlay>(ppu_context*);
