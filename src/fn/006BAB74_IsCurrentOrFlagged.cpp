// D3FN 006BAB74 IsCurrentOrFlagged ret=r3 state=wip
// (slot 0xA8 of vtable 016C0490): 1 when the object is the one the global at 0199B880 holds at 0x40, or its word at
// 0x4E20 is set; else 0.
#include "cpu/decomp.h"

template <class M> void d3_IsCurrentOrFlagged(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r32(M::r32(0x0199B880) + 0x40) == s || M::r32(s + 0x4E20) ? 1 : 0;
}
template void d3_IsCurrentOrFlagged<MemDirect>(ppu_context*);
template void d3_IsCurrentOrFlagged<MemOverlay>(ppu_context*);
