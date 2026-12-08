// D3FN 006136C0 PoolPopRef ret=none depth=2 state=wip
// (&out, pool) (2 callers, render thread): counted at 01A21C3C; an empty pool counts at 01A21C34 and makes one
// (008B67E0 (&out, 0)); else (01A21C38 down) *out = the last reference (0x4, count 0x8), its count (4) raised, the
// array's last reference released (slot 1 at 0 at count 0) and removed, the array shrunk (00010390, APP_REALLOC).
// D3ALSO 008B67E0 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_PoolPopRef(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], pool = (uint32_t)ctx->gpr[4];
    M::w32(0x01A21C3C, M::r32(0x01A21C3C) + 1);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const uint32_t n = M::r32(pool + 8);
    if (!n) {
        M::w32(0x01A21C34, M::r32(0x01A21C34) + 1);
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 008B67E0);
        ctx->gpr[1] = sp;
        return;
    }
    M::w32(0x01A21C38, M::r32(0x01A21C38) - 1);
    const uint32_t r = M::r32(M::r32(pool + 4) + (n << 2) - 4);
    M::w32(out, r);
    if (r) M::w32(r + 4, M::r32(r + 4) + 1);
    const uint32_t last = n - 1;
    for (uint32_t j = last; (int32_t)j < (int32_t)n; j++) {
        const uint32_t o = M::r32(M::r32(pool + 4) + (j << 2));
        if (!o) continue;
        const uint32_t k = M::r32(o + 4) - 1;
        M::w32(o + 4, k);
        if (k) continue;
        const uint32_t code = M::r32(M::r32(M::r32(o) + 4));
        ctx->gpr[3] = o;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    }
    const uint32_t cnt = M::r32(pool + 8), rest = cnt - last - 1;
    if (rest) M::move(M::r32(pool + 4) + (last << 2), M::r32(pool + 4) + (n << 2), rest << 2);   // memmove's bytes
    const uint32_t nc = M::r32(pool + 8) - 1, max = M::r32(pool + 0xC);
    M::w32(pool + 8, nc);
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)nc;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
    ctx->gpr[5] = 4;
    D3_CALL(M, ctx, 00010390);
    const uint32_t nm = (uint32_t)ctx->gpr[3];
    if (nm != M::r32(pool + 0xC)) {
        const uint32_t d = M::r32(pool + 4);
        M::w32(pool + 0xC, nm);
        if (d | nm) {
            ctx->gpr[3] = d;
            ctx->gpr[4] = nm << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(pool + 4, (uint32_t)ctx->gpr[3]);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_PoolPopRef<MemDirect>(ppu_context*);
template void d3_PoolPopRef<MemOverlay>(ppu_context*);
