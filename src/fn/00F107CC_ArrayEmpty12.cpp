// D3FN 00F107CC ArrayEmpty12 ret=none unused=r3 depth=2
// TArray::Empty (array, slack) for 12-byte elements (2 callers): count 0; with a new max, the data reallocated to it
// (APP_REALLOC, alignment 8) unless both are 0.
// D3ALSO 0001028C
#include "cpu/decomp.h"

template <class M> void d3_ArrayEmpty12(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], slack = (uint32_t)ctx->gpr[4];
    M::w32(a + 4, 0);
    if (M::r32(a + 8) == slack) return;
    const uint32_t d = M::r32(a);
    M::w32(a + 8, slack);
    if (!(d | slack)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = d;
    ctx->gpr[4] = slack * 12u;
    ctx->gpr[5] = 8;
    D3_CALL(M, ctx, 0001028C);
    ctx->gpr[1] = sp;
    M::w32(a, (uint32_t)ctx->gpr[3]);
}
template void d3_ArrayEmpty12<MemDirect>(ppu_context*);
template void d3_ArrayEmpty12<MemOverlay>(ppu_context*);
