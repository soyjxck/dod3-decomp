// D3FN 0093F3C0 PawnSpeedLimit ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x6A0: the float at 0x1284 set to the constant at 0008C3F0 unless the mode at 0x490 is 1;
// then the pawn's virtual 0x5BC gives a value, and when that is below the upper bound (4) of the class's range entry
// (0x460 -> 0x3A4 -> 0xEC, 8 bytes each, indexed by the action's 0x11E), the entry's lower bound (0) is taken.
#include "cpu/decomp.h"

template <class M> void d3_PawnSpeedLimit(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    uint32_t at = 0x0008C3F0;
    if (M::r32(p + 0x490) == 1) {
        const uint32_t code = M::r32(M::r32(M::r32(p) + 0x5BC));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        const uint32_t t = M::r32(M::r32(M::r32(p + 0x460) + 0x3A4) + 0xEC);
        const uint32_t e = t + ((uint32_t)M::r8(M::r32(p + 0x5EC) + 0x11E) << 3);
        const double f = ctx->fpr[1], hi = (double)d3_rf<M>(e + 4);
        if (!(f > hi || f == hi)) at = e;
    }
    M::w32(p + 0x1284, M::r32(at));
    // r3 = the address the value came from, f1 = the value, as the original leaves them
    ctx->gpr[3] = at;
    ctx->fpr[1] = (double)d3_rf<M>(at);
}
template void d3_PawnSpeedLimit<MemDirect>(ppu_context*);
template void d3_PawnSpeedLimit<MemOverlay>(ppu_context*);
