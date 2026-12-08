// D3FN 0013DAB8 MemStackFreeChunks ret=none state=wip
// FMemStack::FreeChunks (stack, new top) (72 callers): chunks are moved from the top list (0xC) to the unused list
// (0x14) until the new top is reached; then Top (0) and End (4) = the top chunk's data (8) and data + its size (4),
// or 0 when there is no chunk. The lists are written only when a chunk moved, as in the original.
#include "cpu/decomp.h"

template <class M> void d3_MemStackFreeChunks(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], t = (uint32_t)ctx->gpr[4];
    uint32_t top = M::r32(s + 0xC);
    if (top != t) {
        uint32_t unused = M::r32(s + 0x14);
        do {
            const uint32_t rm = top;
            top = M::r32(rm);
            M::w32(rm, unused);
            unused = rm;
        } while (top != t);
        M::w32(s + 0xC, top);
        M::w32(s + 0x14, unused);
    }
    M::w32(s, 0);
    M::w32(s + 4, 0);
    if (top) {
        M::w32(s, top + 8);
        M::w32(s + 4, top + 8 + M::r32(top + 4));
    }
}
template void d3_MemStackFreeChunks<MemDirect>(ppu_context*);
template void d3_MemStackFreeChunks<MemOverlay>(ppu_context*);
