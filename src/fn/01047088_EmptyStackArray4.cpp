// D3FN 01047088 EmptyStackArray4 ret=none unused=r3 depth=2
// (array, slack) (1 caller): empties an inline-allocated array of 4-byte elements on the memory stack (data 0x18,
// count 0x1C, max 0x20): the count cleared, and when the max changes to above 6, a new block of slack * 4 bytes
// pushed on the memory stack (d3/mem_stack.h) and taken as the data.
// D3ALSO 0013D9C0
#include "d3/mem_stack.h"

template <class M> void d3_EmptyStackArray4(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], slack = (uint32_t)ctx->gpr[4];
    const uint32_t max = M::r32(s + 0x20);
    M::w32(s + 0x1C, 0);
    if (max == slack) return;
    M::w32(s + 0x20, slack);
    if (slack <= 6) return;
    M::w32(s + 0x18, memstack::push<M>(ctx, slack << 2, 0x80));
}
template void d3_EmptyStackArray4<MemDirect>(ppu_context*);
template void d3_EmptyStackArray4<MemOverlay>(ppu_context*);
