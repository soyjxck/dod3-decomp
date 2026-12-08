// D3FN 00613870 PoolReturnRef ret=none depth=2 state=wip
// (pool, &ref) (4 callers, render thread; 006136C0's other half): a reference held only here goes back into the pool
// (data 4, count 8, max 0xC; TArray growth through 00010390, APP_REALLOC; its count raised), 01A21C38 up and 01A21C3C
// down, 008B6C7C (it); then *ref cleared and the reference released (count at 4; slot 1 at 0).
// D3ALSO 00010390 0001028C 008B6C7C
#include "cpu/decomp.h"

template <class M> void d3_PoolReturnRef(ppu_context* ctx)
{
    const uint32_t pool = (uint32_t)ctx->gpr[3], ref = (uint32_t)ctx->gpr[4];
    uint32_t p = M::r32(ref);
    if (!p) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    if (M::r32(p + 4) == 1) {
        const uint32_t k = M::r32(pool + 8), max = M::r32(pool + 0xC);
        M::w32(pool + 8, k + 1);
        if ((int32_t)(k + 1) > (int32_t)max) {
            ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(k + 1);
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
            ctx->gpr[5] = 4;
            D3_CALL(M, ctx, 00010390);
            const uint32_t nm = (uint32_t)ctx->gpr[3], d = M::r32(pool + 4);
            M::w32(pool + 0xC, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm << 2;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(pool + 4, (uint32_t)ctx->gpr[3]);
            }
        }
        const uint32_t at = M::r32(pool + 4) + (k << 2);
        if (at) {
            const uint32_t q = M::r32(ref);
            M::w32(at, q);
            if (q) M::w32(q + 4, M::r32(q + 4) + 1);
        }
        M::w32(0x01A21C38, M::r32(0x01A21C38) + 1);
        M::w32(0x01A21C3C, M::r32(0x01A21C3C) - 1);
        ctx->gpr[3] = M::r32(ref);
        D3_CALL(M, ctx, 008B6C7C);
        p = M::r32(ref);
    }
    M::w32(ref, 0);
    if (p) {
        const uint32_t n = M::r32(p + 4) - 1;
        M::w32(p + 4, n);
        if (!n) {
            const uint32_t code = M::r32(M::r32(M::r32(p) + 4));
            ctx->gpr[3] = p;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_PoolReturnRef<MemDirect>(ppu_context*);
template void d3_PoolReturnRef<MemOverlay>(ppu_context*);
