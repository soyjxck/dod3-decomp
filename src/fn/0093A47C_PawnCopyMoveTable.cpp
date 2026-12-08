// D3FN 0093A47C PawnCopyMoveTable ret=none state=wip
// ASqex03GamePawn slot 0x65C (out, pawn): the 264 bytes (33 word pairs) of the class data's (0x460) 0x3DC -> 0x170
// copied to out (a raw copy: the words keep their byte order).
#include "cpu/decomp.h"

template <class M> void d3_PawnCopyMoveTable(ppu_context* ctx)
{
    const uint32_t src = M::r32(M::r32(M::r32((uint32_t)ctx->gpr[4] + 0x460) + 0x3DC) + 0x170);
    M::move((uint32_t)ctx->gpr[3], src, 264);
}
template void d3_PawnCopyMoveTable<MemDirect>(ppu_context*);
template void d3_PawnCopyMoveTable<MemOverlay>(ppu_context*);
