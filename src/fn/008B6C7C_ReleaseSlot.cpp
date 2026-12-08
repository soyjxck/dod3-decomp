// D3FN 008B6C7C ReleaseSlot ret=none state=wip
// (handle) (1 caller): with a handle whose owner (8) is set: the owner's slot table entry (0xC80 + the handle's index
// at 0xC times 4) cleared, and the handle's index, 0x10 and owner cleared.
#include "cpu/decomp.h"

template <class M> void d3_ReleaseSlot(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!s) return;
    const uint32_t d = M::r32(s + 8);
    if (!d) return;
    const uint32_t i = M::r32(s + 0xC);
    M::w32(s + 0xC, 0);
    M::w32(s + 0x10, 0);
    M::w32(d + (i << 2) + 0xC80, 0);
    M::w32(s + 8, 0);
}
template void d3_ReleaseSlot<MemDirect>(ppu_context*);
template void d3_ReleaseSlot<MemOverlay>(ppu_context*);
