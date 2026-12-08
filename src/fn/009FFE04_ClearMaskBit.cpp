// D3FN 009FFE04 ClearMaskBit ret=none state=wip
// USqex03Menu slot 0x14C (-, bit, &word): the bit cleared in the word (slw: a shift of 32 or more clears nothing).
#include "cpu/decomp.h"

template <class M> void d3_ClearMaskBit(ppu_context* ctx)
{
    const uint32_t sh = (uint32_t)ctx->gpr[4] & 63, w = (uint32_t)ctx->gpr[5];
    const uint32_t m = sh < 32 ? 1u << sh : 0;
    M::w32(w, M::r32(w) & ~m);
    ctx->gpr[3] = m;
}
template void d3_ClearMaskBit<MemDirect>(ppu_context*);
template void d3_ClearMaskBit<MemOverlay>(ppu_context*);
