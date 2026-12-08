// D3FN 009409EC PawnReadyToAct ret=r3 depth=2 state=wip
// (pawn) (1 caller): 0 without flag 0x10000000 of 0x2ADC; then for forms (byte 0x5E0) 1, 2, 3 and 6 whether its slot
// 0x8D4 (pawn, 0) is above 0, else 1.
#include "cpu/decomp.h"

template <class M> void d3_PawnReadyToAct(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (!(M::r32(p + 0x2ADC) >> 28 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t b = M::r8(p + 0x5E0);
    if (!(b == 1 || b == 2 || b == 3 || b == 6)) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x8D4));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] > 0 ? 1 : 0;
}
template void d3_PawnReadyToAct<MemDirect>(ppu_context*);
template void d3_PawnReadyToAct<MemOverlay>(ppu_context*);
