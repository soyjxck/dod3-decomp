// D3FN 00EC3CDC SparseArrayIteratorInit ret=none state=wip
// A sparse array iterator's constructor (iterator, array, r5, start index) (14 callers): the embedded
// TConstSetBitIterator over the array's allocation bits (0x1C, inline at 0xC; bit count 0x20) set at the start index
// ({ bits 0, word 4, mask 8, inline data 0xC, unvisited 0x10, current 0x14, base 0x18 }) and advanced to the first set
// bit at or after it (or the bit count when there is none), then { array 0x1C, array 0x20, 0 at 0x24, r5 at 0x28 }.
// Every field is written when and as the original writes it.
#include "cpu/decomp.h"

template <class M> void d3_SparseArrayIteratorInit(ppu_context* ctx)
{
    const uint32_t it = (uint32_t)ctx->gpr[3], arr = (uint32_t)ctx->gpr[4], extra = (uint32_t)ctx->gpr[5];
    const uint32_t start = (uint32_t)ctx->gpr[6];
    uint32_t data = M::r32(arr + 0x1C);
    if (!data) data = arr + 0xC;
    int32_t word = (int32_t)start >> 5;
    uint32_t base = start & ~31u;
    const uint32_t unvisited = ~0u << (start & 31);
    M::w32(it + 8, 1u << (start & 31));
    M::w32(it, arr);
    M::w32(it + 4, (uint32_t)word);
    M::w32(it + 0xC, arr + 0xC);
    M::w32(it + 0x10, unvisited);
    M::w32(it + 0x14, start);
    M::w32(it + 0x18, base);
    uint32_t rem = M::r32(data + ((uint32_t)word << 2)) & unvisited;
    uint32_t cur;
    bool ended = false;
    if (!rem) {
        const int32_t last = ((int32_t)M::r32(arr + 0x20) - 1) / 32;
        for (;;) {
            word++;
            base += 32;
            M::w32(it + 4, (uint32_t)word);
            M::w32(it + 0x18, base);
            if (word > last) {
                ended = true;
                break;
            }
            rem = M::r32(data + ((uint32_t)word << 2));
            M::w32(it + 0x10, 0xFFFFFFFFu);
            if (rem) break;
        }
    }
    if (ended) cur = M::r32(arr + 0x20);
    else {
        const uint32_t mask = (rem & (rem - 1)) ^ rem;
        M::w32(it + 8, mask);
        cur = base + 31 - (uint32_t)__builtin_clz(mask);
    }
    M::w32(it + 0x14, cur);
    M::w32(it + 0x1C, arr);
    M::w32(it + 0x20, arr);
    M::w32(it + 0x24, 0);
    M::w32(it + 0x28, extra);
}
template void d3_SparseArrayIteratorInit<MemDirect>(ppu_context*);
template void d3_SparseArrayIteratorInit<MemOverlay>(ppu_context*);
