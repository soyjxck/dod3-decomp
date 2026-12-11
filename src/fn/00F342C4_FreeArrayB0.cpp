// D3FN 00F342C4 FreeArrayB0 ret=none unused=r3 depth=2
// (object) (1 caller): the array at 0xB0 emptied (0xC0, 0xC4 cleared) and its data freed (00010230).
// D3ALSO 00010230
#include "cpu/decomp.h"

template <class M> void d3_FreeArrayB0(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t p = M::r32(s + 0xB0);
    M::w32(s + 0xC4, 0);
    M::w32(s + 0xC0, 0);
    if (!p) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = p;
    D3_CALL(M, ctx, 00010230);
    ctx->gpr[1] = sp;
    M::w32(s + 0xB0, 0);
}
template void d3_FreeArrayB0<MemDirect>(ppu_context*);
template void d3_FreeArrayB0<MemOverlay>(ppu_context*);
