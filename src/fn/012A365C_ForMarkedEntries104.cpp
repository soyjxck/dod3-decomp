// D3FN 012A365C ForMarkedEntries104 ret=r3 depth=2 state=wip
// (list, a, set): for each index in the list (data at 0, count at 4), the entry at 0xC + index * 104: each of its
// pairs { word index, mask } (at 0, count at 0x10) that has a bit in the set (the set's words at 0x10, or the set
// itself when that is 0) calls 012A3440(list, a, the entry's item (0xC) + 112 * pair, entry, &scratch). The scratch word
// in this frame is zeroed for each entry. 1 if anything was called, else 0.
// D3ALSO 012A3440
#include "cpu/decomp.h"

template <class M> void d3_ForMarkedEntries104(ppu_context* ctx)
{
    const uint32_t list = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], set = (uint32_t)ctx->gpr[5];
    const uint64_t entry_sp = ctx->gpr[1], sp = entry_sp - 0xD0;
    const uint32_t scratch = (uint32_t)sp + 0x70;
    uint32_t any = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(list + 4); i++) {
        const uint32_t idx = M::r32(M::r32(list) + 4u * (uint32_t)i);
        const uint32_t e = M::r32(list + 0xC) + idx * 104u;
        M::w32(scratch, 0);
        uint32_t pair = M::r32(e);
        const int32_t n = (int32_t)M::r32(e + 0x10);
        for (int32_t j = 0; j < n; j++, pair += 8) {
            const uint32_t words = M::r32(set + 0x10);
            const uint32_t base = words ? words : set;
            if (!(M::r32(base + (M::r32(pair) << 2)) & M::r32(pair + 4))) continue;
            ctx->gpr[1] = sp;
            ctx->gpr[3] = list;
            ctx->gpr[4] = a;
            ctx->gpr[5] = M::r32(e + 0xC) + 112u * (uint32_t)j;
            ctx->gpr[6] = e;
            ctx->gpr[7] = scratch;
            D3_CALL(M, ctx, 012A3440);
            ctx->gpr[1] = entry_sp;
            any = 1;
        }
    }
    ctx->gpr[3] = any;
}
template void d3_ForMarkedEntries104<MemDirect>(ppu_context*);
template void d3_ForMarkedEntries104<MemOverlay>(ppu_context*);
