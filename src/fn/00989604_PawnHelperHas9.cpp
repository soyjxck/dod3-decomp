// D3FN 00989604 PawnHelperHas9 ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xBB4 (21 classes): 1 when its helper's (0x5D0) slot 0x128 answers non-zero for 9, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnHelperHas9(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x5D0);
    const uint32_t code = M::r32(M::r32(M::r32(o) + 0x128));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = o;
    ctx->gpr[4] = 9;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] != 0 ? 1 : 0;
}
template void d3_PawnHelperHas9<MemDirect>(ppu_context*);
template void d3_PawnHelperHas9<MemOverlay>(ppu_context*);
