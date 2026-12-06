// D3FN 00159464 SortFreeList ret=none unused=r3 depth=1
// The texture pool's list of free chunks: counts them, finds the largest, and moves a chunk whose address is below that
// of the one before it to its place. (After such a move the walk goes on from the new place, so chunks are counted again.)
#include "cpu/decomp.h"

namespace {
enum : uint32_t { cBase = 0, cSize = 4, cFlags = 8 /* bit 31: free */, cAllocator = 0xC, cPrev = 0x18, cNext = 0x1C, aFirst = 0x18 };
}

template <class M> void d3_SortFreeList(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], out_count = (uint32_t)ctx->gpr[4], out_largest = (uint32_t)ctx->gpr[5];
    uint32_t prev = M::r32(a + aFirst), count = 0;
    int32_t largest = 0;
    if (prev) {
        count = 1;
        largest = (int32_t)M::r32(prev + cSize);
        uint32_t c = M::r32(prev + cNext), prev_base = 0;
        if (c) prev_base = M::r32(prev + cBase);
        while (c) {
            const int32_t size = (int32_t)M::r32(c + cSize);
            if (size > largest) largest = size;
            const uint32_t base = M::r32(c + cBase);
            uint32_t next = M::r32(c + cNext);
            if (__builtin_expect(base < prev_base, 0)) {
                const uint32_t first = M::r32(a + aFirst);
                uint32_t p = first;
                while (base > M::r32(p + cBase)) p = M::r32(p + cNext);
                const uint32_t flags = M::r32(c + cFlags), before = M::r32(c + cPrev);
                if (before) M::w32(before + cNext, next);
                else M::w32(M::r32(c + cAllocator) + aFirst, next);
                if (next) M::w32(next + cPrev, before);
                M::w32(c + cFlags, flags | 0x80000000u);
                M::w32(c + cNext, p);
                const uint32_t q = M::r32(p + cPrev);
                M::w32(c + cPrev, q);
                if (q) M::w32(q + cNext, c);
                M::w32(p + cPrev, c);
                if (p == first) M::w32(a + aFirst, c);
                next = M::r32(c + cNext);
            }
            prev_base = base;
            count++;
            c = next;
        }
    }
    M::w32(out_count, count);
    M::w32(out_largest, (uint32_t)largest);
}
template void d3_SortFreeList<MemDirect>(ppu_context*);
template void d3_SortFreeList<MemOverlay>(ppu_context*);
