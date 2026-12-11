// D3FN 010473AC SetChildWeightCount ret=none unused=r3 depth=2
// (blend node, count) (1 caller): 0xD0 cleared; a new count (0xD4) above 6 gets count * 32 bytes from the game
// thread's memory stack (16-byte aligned; d3/mem_stack.h) at 0xC0. (The original's two arms, with and without an
// earlier block, are the same.)
// D3ALSO 0013D9C0
#include "d3/mem_stack.h"

template <class M> void d3_SetChildWeightCount(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], n = (uint32_t)ctx->gpr[4];
    M::w32(s + 0xD0, 0);
    if (M::r32(s + 0xD4) == n) return;
    M::w32(s + 0xD4, n);
    if (n <= 6) return;
    M::w32(s + 0xC0, memstack::push<M>(ctx, n << 5, 0x80, 16));
}
template void d3_SetChildWeightCount<MemDirect>(ppu_context*);
template void d3_SetChildWeightCount<MemOverlay>(ppu_context*);
