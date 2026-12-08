// D3FN 00992938 PawnStateIs0Or2 ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xCB0: 1 when its virtual 0xCAC returns 0 or 2, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnStateIs0Or2(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0xCAC));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const int32_t r = (int32_t)ctx->gpr[3];
    ctx->gpr[3] = r == 0 || r == 2 ? 1 : 0;
}
template void d3_PawnStateIs0Or2<MemDirect>(ppu_context*);
template void d3_PawnStateIs0Or2<MemOverlay>(ppu_context*);
