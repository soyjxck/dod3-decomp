// D3FN 00955DD8 PawnStateNot235 ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0x7C8 (21 classes): 0 unless bit 0x20 of its class data's 0x47C (0x460) is set; then 1 when its
// slot 0x574 answers anything but 235.
#include "cpu/decomp.h"

template <class M> void d3_PawnStateNot235(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!(M::r32(M::r32(s + 0x460) + 0x47C) >> 5 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x574));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] == 235 ? 0 : 1;
}
template void d3_PawnStateNot235<MemDirect>(ppu_context*);
template void d3_PawnStateNot235<MemOverlay>(ppu_context*);
