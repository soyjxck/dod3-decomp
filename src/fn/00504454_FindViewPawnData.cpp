// D3FN 00504454 FindViewPawnData ret=r3 state=wip
// (slot 0x38 of vtable 016A1348) (this, key): the class data (0x460) of the pawn (0x40) of the first entry of the
// engine's list (01999164: 0x4B4, count 0x4B8) whose owner (0x68) is this - 60 and whose key (0x64) is `key`; 0 when
// none matches, or the match has no pawn or class data.
#include "cpu/decomp.h"

template <class M> void d3_FindViewPawnData(ppu_context* ctx)
{
    const uint32_t target = (uint32_t)ctx->gpr[3] - 60, key = (uint32_t)ctx->gpr[4], g = M::r32(0x01999164);
    const int32_t n = (int32_t)M::r32(g + 0x4B8);
    ctx->gpr[3] = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(M::r32(g + 0x4B4) + (uint32_t)i * 4u);
        if (M::r32(e + 0x68) != target || M::r32(e + 0x64) != key) continue;
        const uint32_t o = M::r32(e + 0x40);
        if (o) ctx->gpr[3] = M::r32(o + 0x460);
        return;
    }
}
template void d3_FindViewPawnData<MemDirect>(ppu_context*);
template void d3_FindViewPawnData<MemOverlay>(ppu_context*);
