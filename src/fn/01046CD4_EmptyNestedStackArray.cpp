// D3FN 01046CD4 EmptyNestedStackArray ret=none unused=r3 depth=2
// (array, slack) (1 caller, UAnimNodeBlendBase slot 0x170): empties an inline-allocated array of 12-byte inner arrays
// on the memory stack (data 0x48 or inline at the array, count 0x4C, max 0x50): each inner array's count and max
// cleared (the data read again each time), the count cleared, and when the max changes to above 6, a new block of
// slack * 12 bytes pushed on the memory stack (d3/mem_stack.h) and taken as the data.
// D3ALSO 0013D9C0
#include "d3/mem_stack.h"

template <class M> void d3_EmptyNestedStackArray(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], slack = (uint32_t)ctx->gpr[4];
    const int32_t n = (int32_t)M::r32(s + 0x4C);
    for (int32_t i = 0; i < n; i++) {
        uint32_t data = M::r32(s + 0x48);
        if (!data) data = s;
        const uint32_t e = data + (uint32_t)i * 12u;
        M::w32(e + 8, 0);
        M::w32(e + 4, 0);
    }
    const uint32_t max = M::r32(s + 0x50);
    M::w32(s + 0x4C, 0);
    if (max == slack) return;
    M::w32(s + 0x50, slack);
    if (slack <= 6) return;
    M::w32(s + 0x48, memstack::push<M>(ctx, slack * 12u, 0x90));
}
template void d3_EmptyNestedStackArray<MemDirect>(ppu_context*);
template void d3_EmptyNestedStackArray<MemOverlay>(ppu_context*);
