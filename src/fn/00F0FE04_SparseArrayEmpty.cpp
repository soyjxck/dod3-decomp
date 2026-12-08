// D3FN 00F0FE04 SparseArrayEmpty ret=none depth=2 state=wip
// TSparseArray::Empty (array, expected elements) (24 callers, UFont among them) for 12-byte elements. The original
// first walks every allocated element with the set-bit iterator to destroy it; the destructor is empty, so that walk
// only reads (and writes its own frame), and it is left out here. Then: the element data emptied to the expected size
// (count 4 = 0; when the max 8 differs: max = expected and appRealloc(data, expected * 12, 8) unless both are 0), the
// free list (0x28, 0x2C) and the bit count (0x20) cleared, and the allocation bits emptied likewise (max 0x24; one
// word per 32, inline up to 4 words at 0xC) and zeroed (00EA3AD8).
// D3ALSO 0001028C 00EA3AD8
#include "cpu/decomp.h"

template <class M> void d3_SparseArrayEmpty(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], expected = (uint32_t)ctx->gpr[4];
    const uint64_t entry = ctx->gpr[1];
    const auto call = [&](uint32_t a, uint32_t b, uint32_t c, bool zero) {
        ctx->gpr[1] = entry - 0xB0;
        ctx->gpr[3] = a;
        ctx->gpr[4] = b;
        ctx->gpr[5] = c;
        if (zero) D3_CALL(M, ctx, 00EA3AD8);
        else D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t bits = M::r32(s + 0x1C);
    const uint32_t max = M::r32(s + 8);
    M::w32(s + 4, 0);
    if (max != expected) {
        const uint32_t d = M::r32(s);
        M::w32(s + 8, expected);
        if (d | expected) {
            const uint32_t nd = call(d, expected * 12u, 8, false);
            bits = M::r32(s + 0x1C);
            M::w32(s, nd);
        }
    }
    M::w32(s + 0x28, 0);
    const uint32_t bmax = M::r32(s + 0x24);
    M::w32(s + 0x2C, 0);
    M::w32(s + 0x20, 0);
    if (bmax == expected) return;
    M::w32(s + 0x24, expected);
    const int32_t words = ((int32_t)expected + 31) / 32;
    uint32_t p = bits;
    if ((uint32_t)words <= 4) {
        if (p) {
            p = call(p, 0, 8, false);
            M::w32(s + 0x1C, p);
        }
    } else if (p | (uint32_t)words) {
        p = call(p, (uint32_t)words * 4u, 8, false);
        M::w32(s + 0x1C, p);
    }
    if (!words) return;
    call(p ? p : s + 0xC, 0, (uint32_t)words * 4u, true);
}
template void d3_SparseArrayEmpty<MemDirect>(ppu_context*);
template void d3_SparseArrayEmpty<MemOverlay>(ppu_context*);
