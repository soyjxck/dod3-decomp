// D3FN 00628AD8 ResetList ret=none depth=2 state=wip
// (list, key) (1 caller): the key at 0, its array (4, count 8, max 0xC) emptied with the data reallocated to 0
// (APP_REALLOC) when it had a capacity, -1 at 0x10 and 0 at 0x14.
// D3ALSO 0001028C
#include "cpu/decomp.h"

template <class M> void d3_ResetList(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t max = M::r32(s + 0xC);
    M::w32(s, (uint32_t)ctx->gpr[4]);
    const uint32_t p = M::r32(s + 4);
    M::w32(s + 8, 0);
    if (max) {
        M::w32(s + 0xC, 0);
        if (p) {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0x80;
            ctx->gpr[3] = p;
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            ctx->gpr[1] = sp;
            M::w32(s + 4, (uint32_t)ctx->gpr[3]);
        }
    }
    M::w32(s + 0x10, 0xFFFFFFFFu);
    M::w32(s + 0x14, 0);
}
template void d3_ResetList<MemDirect>(ppu_context*);
template void d3_ResetList<MemOverlay>(ppu_context*);
