// D3FN 0023EEC8 PairNotLinked ret=r3 depth=2 state=wip
// (slot 0xC of vtable 01655C90): 1 when both 0x58 and 0xC4 are set and 008BC190 (0xC4, 0x58) answers 0, else 0.
// D3ALSO 008BC190
#include "cpu/decomp.h"

template <class M> void d3_PairNotLinked(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(s + 0x58);
    if (!a || !M::r32(s + 0xC4)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(s + 0xC4);
    ctx->gpr[4] = a;
    D3_CALL(M, ctx, 008BC190);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] == 0 ? 1 : 0;
}
template void d3_PairNotLinked<MemDirect>(ppu_context*);
template void d3_PairNotLinked<MemOverlay>(ppu_context*);
