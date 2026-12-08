// D3FN 008B60D8 PrepareDrawState ret=none depth=2 state=wip
// (object) (7 callers): 008B10C4 (object) first unless its word at 0x24 is set; then its state record (0x2C) gets 48
// at the halfword 0xE and the top byte of its word at 4 cleared.
// D3ALSO 008B10C4
#include "cpu/decomp.h"

template <class M> void d3_PrepareDrawState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!M::r32(s + 0x24)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        D3_CALL(M, ctx, 008B10C4);
        ctx->gpr[1] = sp;
    }
    const uint32_t t = M::r32(s + 0x2C);
    const uint32_t w = M::r32(t + 4);
    M::w16(t + 0xE, 48);
    M::w32(t + 4, w & 0x00FFFFFFu);
}
template void d3_PrepareDrawState<MemDirect>(ppu_context*);
template void d3_PrepareDrawState<MemOverlay>(ppu_context*);
