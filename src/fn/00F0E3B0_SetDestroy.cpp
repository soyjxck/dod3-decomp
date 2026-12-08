// D3FN 00F0E3B0 SetDestroy ret=none depth=2 state=wip
// TSet's destructor (set) (131 callers): the hash freed (size 0x38 cleared, appFree (00010230) of 0x34); the original
// then walks every allocated element with the set-bit iterator to destroy it, but the destructor is empty and the walk
// stores nothing outside its own frame, so it is left out; then the element array emptied (count 4, max 8; data 0
// reallocated to 0 with appRealloc (0001028C)), the free list (0x28, 0x2C) and the bit count (0x20) cleared, the
// allocation bits (0x1C, max 0x24) reallocated to 0 and freed, and the element data freed. Each pointer is read again
// where the original reads it again.
// D3ALSO 00010230 0001028C
#include "cpu/decomp.h"

template <class M> void d3_SetDestroy(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t entry = ctx->gpr[1];
    const auto call = [&](bool realloc_, uint32_t p) {
        ctx->gpr[1] = entry - 0x90;
        ctx->gpr[3] = p;
        if (realloc_) {
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
        } else
            D3_CALL(M, ctx, 00010230);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    const uint32_t h = M::r32(s + 0x34);
    M::w32(s + 0x38, 0);
    if (h) {
        call(false, h);
        M::w32(s + 0x34, 0);
    }
    uint32_t bits = M::r32(s + 0x1C);
    const uint32_t max = M::r32(s + 8);
    M::w32(s + 4, 0);
    if (max) {
        const uint32_t d = M::r32(s);
        M::w32(s + 8, 0);
        if (d) {
            const uint32_t nd = call(true, d);
            bits = M::r32(s + 0x1C);
            M::w32(s, nd);
        }
    }
    M::w32(s + 0x28, 0);
    const uint32_t bmax = M::r32(s + 0x24);
    M::w32(s + 0x2C, 0);
    M::w32(s + 0x20, 0);
    if (bmax) {
        M::w32(s + 0x24, 0);
        if (bits) {
            bits = call(true, bits);
            M::w32(s + 0x1C, bits);
        }
    }
    if (bits) {
        call(false, bits);
        M::w32(s + 0x1C, 0);
    }
    const uint32_t d = M::r32(s);
    M::w32(s + 8, 0);
    M::w32(s + 4, 0);
    if (d) {
        call(false, d);
        M::w32(s, 0);
    }
}
template void d3_SetDestroy<MemDirect>(ppu_context*);
template void d3_SetDestroy<MemOverlay>(ppu_context*);
