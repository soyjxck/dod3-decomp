// D3FN 0095C0A0 PawnMoveEntryB ret=r3 state=wip
// (pawn, index) (1 caller): the address of entry `index` (168 bytes each) of the move table (0x134) of the pawn's
// alternate set (0x6F4 -> [0]) when the byte at 0x102D is set and that exists, else of its set 0x6E8[byte 0x102F].
#include "cpu/decomp.h"

template <class M> void d3_PawnMoveEntryB(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], off = (uint32_t)ctx->gpr[4] * 168u;
    if (M::r8(p + 0x102D)) {
        const uint32_t q = M::r32(M::r32(p + 0x6F4));
        if (q) {
            ctx->gpr[3] = M::r32(q + 0x134) + off;
            return;
        }
    }
    ctx->gpr[3] = M::r32(M::r32(M::r32(p + 0x6E8) + (uint32_t)M::r8(p + 0x102F) * 4u) + 0x134) + off;
}
template void d3_PawnMoveEntryB<MemDirect>(ppu_context*);
template void d3_PawnMoveEntryB<MemOverlay>(ppu_context*);
