// D3FN 002CD630 ComponentDetachFromOwner ret=r3 depth=2
// UActorComponent slot 0x134 (8 classes, 12 callers): the attached flag (top bit of 0x50) cleared, then the component
// removed from its owner's (0x4C) component array (0x48, count 0x4C) with TArray::RemoveItem's run compaction: runs
// of other entries moved down with appMemmove (00E979D0) where they must move, the count set to what is left.
// r3 is left as the original leaves it: the new flag word with no owner or an empty array, else the last entry read
// by the scan, or appMemmove's r3 when that came after it.
// D3ALSO 00E979D0
#include "cpu/decomp.h"

template <class M> void d3_ComponentDetachFromOwner(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t fl = M::r32(c + 0x50) & 0x7FFFFFFFu;
    M::w32(c + 0x50, fl);
    const uint32_t o = M::r32(c + 0x4C);
    if (!o) {
        ctx->gpr[3] = fl;
        return;
    }
    const int32_t n = (int32_t)M::r32(o + 0x4C);
    if (!n) {
        ctx->gpr[3] = fl;
        return;
    }
    const uint64_t entry = ctx->gpr[1];
    int32_t write = 0, read = 0;
    uint64_t last = M::r32(M::r32(o + 0x48));
    bool not_match = (uint32_t)last != c;
    do {
        const int32_t start = read++;
        while (n > read) {
            const uint32_t e = M::r32(M::r32(o + 0x48) + (uint32_t)read * 4u);
            last = e;
            if (not_match != (e != c)) break;
            read++;
        }
        const int32_t run = read - start;
        if (not_match) {
            if (start != write) {
                const uint32_t data = M::r32(o + 0x48);
                ctx->gpr[1] = entry - 0xB0;
                ctx->gpr[3] = data + (uint32_t)write * 4u;
                ctx->gpr[4] = data + (uint32_t)start * 4u;
                ctx->gpr[5] = (uint32_t)run << 2;
                D3_CALL(M, ctx, 00E979D0);
                last = ctx->gpr[3];
                ctx->gpr[1] = entry;
            }
            write += run;
        }
        not_match = !not_match;
    } while (n > read);
    M::w32(o + 0x4C, (uint32_t)write);
    ctx->gpr[3] = last;
}
template void d3_ComponentDetachFromOwner<MemDirect>(ppu_context*);
template void d3_ComponentDetachFromOwner<MemOverlay>(ppu_context*);
