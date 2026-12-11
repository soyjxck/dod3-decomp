// D3FN 009545D8 PartPlace ret=none unused=r3,f1 depth=2
// The place of a pawn's part in the world: its bone, plus an offset turned with the pawn. PawnPush (00954C18) has it inside.
// r3: the original leaves an address of its path (the part entry / kZeroF / 0x01A0C494); which path is known only inside pawn.h's part_place (Mac's liveness pass to prove unused)
#include "d3/pawn.h"
template <class M> void d3_PartPlace(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3];
    const d3v::V3 v = d3pawn::part_place<M>((uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
    d3_wf<M>(out, v.x);
    d3_wf<M>(out + 4, v.y);
    d3_wf<M>(out + 8, v.z);
}
template void d3_PartPlace<MemDirect>(ppu_context*);
template void d3_PartPlace<MemOverlay>(ppu_context*);
