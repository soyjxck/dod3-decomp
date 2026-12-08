// D3FN 00628CF8 KeyPastLimit ret=r3 state=wip
// (list, key) (3 callers): for the list { limit 0, pairs 4 (8 bytes, key first), count 8, cached key 0x10 }: when the
// key is the cached one (and that is not -1), 1 when count + 1 exceeds the limit; otherwise 1 when the key's pair sits
// at or past the limit; 0 when it is not there.
#include "cpu/decomp.h"

template <class M> void d3_KeyPastLimit(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    const uint32_t cached = M::r32(s + 0x10);
    const int32_t n = (int32_t)M::r32(s + 8), limit = (int32_t)M::r32(s);
    const uint32_t pairs = M::r32(s + 4);
    if (cached != 0xFFFFFFFFu && key == cached) {
        ctx->gpr[3] = n + 1 > limit ? 1 : 0;
        return;
    }
    for (int32_t j = 0; j < n; j++)
        if (M::r32(pairs + (uint32_t)j * 8u) == key) {
            ctx->gpr[3] = j < limit ? 0 : 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_KeyPastLimit<MemDirect>(ppu_context*);
template void d3_KeyPastLimit<MemOverlay>(ppu_context*);
