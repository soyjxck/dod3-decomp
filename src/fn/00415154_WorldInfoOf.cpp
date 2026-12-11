// D3FN 00415154 WorldInfoOf ret=r3,r4 depth=2
// (object) (4 callers): Cast<AWorldInfo> of the first actor of the object's level (0x3C -> 0): the class at 019994B4,
// filled on first use by 0028B530 ('Engine', 01634960) and 0028B3F0; then d3/cast.h. 0 when there is no actor.
// r4 is left with the class, as the original leaves it: a caller (00653FCC) builds a word of bit fields from it and
// sets only the top bit.
// D3ALSO 0028B530 0028B3F0
#include "d3/cast.h"

template <class M> void d3_WorldInfoOf(ppu_context* ctx)
{
    const uint32_t o = M::r32(M::r32((uint32_t)ctx->gpr[3] + 0x3C));
    if (!o) {
        ctx->gpr[3] = 0;
        return;
    }
    uint32_t cls = M::r32(0x019994B4);
    if (!cls) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 0028B530);
        M::w32(0x019994B4, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 0028B3F0);
        ctx->gpr[1] = sp;
        cls = M::r32(0x019994B4);
    }
    ctx->gpr[3] = d3cast::to<M>(o, cls);
    ctx->gpr[4] = cls;
}
template void d3_WorldInfoOf<MemDirect>(ppu_context*);
template void d3_WorldInfoOf<MemOverlay>(ppu_context*);
