// D3FN 0076E7BC AnyEntryInSet ret=r3 state=wip
// (list owner, set owner): 1 when any entry of the list (0x518, count 0x51C) has its bit (the entry's word at 0x1C) in
// the bit set (words at 0x538, or kept at 0x528 when that is 0); else 0.
#include "cpu/decomp.h"

template <class M> void d3_AnyEntryInSet(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const int32_t n = (int32_t)M::r32(s + 0x51C);
    uint32_t at = M::r32(s + 0x518);
    for (int32_t i = 0; i < n; i++, at += 4) {
        const int32_t bit = (int32_t)M::r32(M::r32(at) + 0x1C);
        const uint32_t w = M::r32(o + 0x538);
        const uint32_t words = w ? w : o + 0x528;
        if (M::r32(words + ((uint32_t)(bit / 32) << 2)) & 1u << (bit & 31)) {
            ctx->gpr[3] = 1;
            return;
        }
    }
    ctx->gpr[3] = 0;
}
template void d3_AnyEntryInSet<MemDirect>(ppu_context*);
template void d3_AnyEntryInSet<MemOverlay>(ppu_context*);
