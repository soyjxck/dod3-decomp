// D3FN 002C2E5C FlushPendingList ret=none unused=r3 depth=2
// (1 caller): with the flag at 0199F150 set, each item of the list at 019999A4 (nodes { item, next }, the next read
// first) gets its virtual slot 0, and a linked one (0x10) is unlinked from its neighbours (prev 8, next 0xC: next's 0 =
// prev, prev's 8 = next) and cleared; then the flag cleared.
#include "cpu/decomp.h"

template <class M> void d3_FlushPendingList(ppu_context* ctx)
{
    if (!M::r32(0x0199F150)) return;
    const uint64_t sp = ctx->gpr[1];
    for (uint32_t n = M::r32(0x019999A4); n;) {
        const uint32_t it = M::r32(n);
        n = M::r32(n + 4);
        if (!it) continue;
        const uint32_t code = M::r32(M::r32(M::r32(it)));
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = it;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        if (!M::r32(it + 0x10)) continue;
        const uint32_t a = M::r32(it + 8);
        if (a) M::w32(a + 8, M::r32(it + 0xC));
        const uint32_t b = M::r32(it + 0xC);
        if (b) M::w32(b, M::r32(it + 8));
        M::w32(it + 8, 0);
        M::w32(it + 0xC, 0);
    }
    M::w32(0x0199F150, 0);
}
template void d3_FlushPendingList<MemDirect>(ppu_context*);
template void d3_FlushPendingList<MemOverlay>(ppu_context*);
