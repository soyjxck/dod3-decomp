// D3FN 00628D70 ListFullForCached ret=r3 state=wip
// (list) (1 caller): -1 when the list's cached key (0x10) is -1; else 1 when its count (8) + 1 exceeds its limit (0),
// else 0. (The original's search by key after that test cannot be reached: both test the same condition.)
#include "cpu/decomp.h"

template <class M> void d3_ListFullForCached(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0x10) == 0xFFFFFFFFu) {
        ctx->gpr[3] = ~0ull;
        return;
    }
    ctx->gpr[3] = (int32_t)M::r32(s + 8) + 1 > (int32_t)M::r32(s) ? 1 : 0;
}
template void d3_ListFullForCached<MemDirect>(ppu_context*);
template void d3_ListFullForCached<MemOverlay>(ppu_context*);
