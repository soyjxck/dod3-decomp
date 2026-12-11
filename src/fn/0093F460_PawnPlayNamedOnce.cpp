// D3FN 0093F460 PawnPlayNamedOnce ret=r3 depth=2
// ASqex03GamePawn slot 0x6A4: in state 1 (0x4C4), 000C8ED4 (pawn, the name at 01A82A90 as one 64-bit register, 0),
// then its slot 0x100 (pawn, that result, 0, 0).
// D3ALSO 000C8ED4
#include "cpu/decomp.h"

template <class M> void d3_PawnPlayNamedOnce(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    // r3 = the state when it is not 1, else what slot 0x100 leaves (as the original)
    if (const uint32_t state = M::r32(p + 0x4C4); state != 1) {
        ctx->gpr[3] = state;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[4] = M::r64(0x01A82A90);
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 000C8ED4);
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x100));
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[3] = p;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = 0;
    ctx->gpr[7] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_PawnPlayNamedOnce<MemDirect>(ppu_context*);
template void d3_PawnPlayNamedOnce<MemOverlay>(ppu_context*);
