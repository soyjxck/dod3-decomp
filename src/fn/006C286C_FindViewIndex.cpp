// D3FN 006C286C FindViewIndex ret=r3 state=wip
// (key) (6 callers): the index of the first entry of the engine's list (01999164: 0x4B4, count 0x4B8) whose object's
// word at 0x64 is `key`; -1 when there is none.
#include "cpu/decomp.h"

template <class M> void d3_FindViewIndex(ppu_context* ctx)
{
    const uint32_t key = (uint32_t)ctx->gpr[3], g = M::r32(0x01999164);
    const int32_t n = (int32_t)M::r32(g + 0x4B8);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(M::r32(g + 0x4B4) + (uint32_t)i * 4u);
        if (e && M::r32(e + 0x64) == key) {
            ctx->gpr[3] = (uint64_t)i;
            return;
        }
    }
    ctx->gpr[3] = ~0ull;
}
template void d3_FindViewIndex<MemDirect>(ppu_context*);
template void d3_FindViewIndex<MemOverlay>(ppu_context*);
