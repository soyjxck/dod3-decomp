// D3FN 00999184 PawnCountPositive ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xDA0: 0 when its class data's (0x5EC) 0x114 is 238; else 1 when its slot 0x8D4 (pawn, 0) is
// above 0, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnCountPositive(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (M::r32(M::r32(p + 0x5EC) + 0x114) == 238) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x8D4));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] > 0 ? 1 : 0;
}
template void d3_PawnCountPositive<MemDirect>(ppu_context*);
template void d3_PawnCountPositive<MemOverlay>(ppu_context*);
