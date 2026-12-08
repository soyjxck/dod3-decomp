// D3FN 00617B88 ListSlotForKey ret=r3 state=wip
// (list { limit 0, entries 4 (8 bytes, key first), count 8, cached key 0x10 }, key) (2 callers): 0 for the cached
// key; else the first entry with the key gives its slot: without a cached key its index, past the limit min(index -
// limit, limit - 1); with one its index + 1 while count + 1 fits the limit, else its index below the limit, past it
// min(index - limit + 1, limit - 1). -1 when the key is missing. Sign-extended.
#include "cpu/decomp.h"

template <class M> void d3_ListSlotForKey(ppu_context* ctx)
{
    const uint32_t l = (uint32_t)ctx->gpr[3];
    const int32_t key = (int32_t)ctx->gpr[4];
    const int32_t limit = (int32_t)M::r32(l), count = (int32_t)M::r32(l + 8), cached = (int32_t)M::r32(l + 0x10);
    const uint32_t e = M::r32(l + 4);
    if (cached != -1 && key == cached) {
        ctx->gpr[3] = 0;
        return;
    }
    int32_t r = -1;
    for (int32_t i = 0; i < count; i++) {
        if ((int32_t)M::r32(e + (uint32_t)i * 8u) != key) continue;
        if (cached == -1)
            r = i < limit ? i : (i - limit > limit - 1 ? limit - 1 : i - limit);
        else if (count + 1 <= limit)
            r = i + 1;
        else
            r = i < limit ? i : (i - limit + 1 > limit - 1 ? limit - 1 : i - limit + 1);
        break;
    }
    ctx->gpr[3] = (uint64_t)(int64_t)r;
}
template void d3_ListSlotForKey<MemDirect>(ppu_context*);
template void d3_ListSlotForKey<MemOverlay>(ppu_context*);
