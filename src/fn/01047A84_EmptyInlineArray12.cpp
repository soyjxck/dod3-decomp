// D3FN 01047A84 EmptyInlineArray12 ret=none state=wip
// (owner): empties the 12-byte entries of its array with inline storage (data at 0x48, or kept in place at 0 when that
// is 0; count 0x4C, room 0x50): each entry's words at 4 and 8 cleared, then count and room set to 0.
#include "cpu/decomp.h"

template <class M> void d3_EmptyInlineArray12(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(s + 0x4C);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t d = M::r32(s + 0x48);
        const uint32_t e = (d ? d : s) + 12u * (uint32_t)i;
        M::w32(e + 8, 0);
        M::w32(e + 4, 0);
    }
    M::w32(s + 0x50, 0);
    M::w32(s + 0x4C, 0);
}
template void d3_EmptyInlineArray12<MemDirect>(ppu_context*);
template void d3_EmptyInlineArray12<MemOverlay>(ppu_context*);
