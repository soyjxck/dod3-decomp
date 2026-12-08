// D3FN 0093281C PawnSetFlagAndCall ret=none depth=2 state=wip
// ASqex03GamePawn slot 0x51C (21 classes) (pawn, on, ..., r9 byte): with on set, flag 0x8000000 of 0xFF0 set and slot
// 0x520 called with the registers as the original leaves them (r5 its code, r6 the flags, r9 cut to a byte).
#include "cpu/decomp.h"

template <class M> void d3_PawnSetFlagAndCall(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[9] &= 0xFF;
    if (!(uint32_t)ctx->gpr[4]) return;
    const uint32_t w = M::r32(s + 0xFF0) | 0x08000000u;
    M::w32(s + 0xFF0, w);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x520));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[5] = code;
    ctx->gpr[6] = w;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_PawnSetFlagAndCall<MemDirect>(ppu_context*);
template void d3_PawnSetFlagAndCall<MemOverlay>(ppu_context*);
