// D3FN 009FFE04 ClearMaskBit ret=r3
// USqex03Menu slot 0x14C (-, bit, &word): the bit cleared in the word (slw: a shift of 32 or more clears nothing).
// r3 = the word as stored, as the original leaves it (a virtual slot: its callers can't all be known).
#include "cpu/decomp.h"

template <class M> void d3_ClearMaskBit(ppu_context* ctx)
{
    const uint32_t sh = (uint32_t)ctx->gpr[4] & 63, w = (uint32_t)ctx->gpr[5];
    const uint32_t m = sh < 32 ? 1u << sh : 0;
    const uint32_t v = M::r32(w) & ~m;
    M::w32(w, v);
    ctx->gpr[3] = v;
}
template void d3_ClearMaskBit<MemDirect>(ppu_context*);
template void d3_ClearMaskBit<MemOverlay>(ppu_context*);
