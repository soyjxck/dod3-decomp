// D3FN 01486650 ExecIsPlayer ret=none state=wip
// ASqex03GamePawn::execIsPlayer (pawn, stack, result): P_FINISH (the stack's code pointer 0x18 steps past the end of
// parameters), then *result = 1 for forms (byte 0x5E0) 1, 2, 3 and 6, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ExecIsPlayer(ppu_context* ctx)
{
    const uint32_t st = (uint32_t)ctx->gpr[4];
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    const uint32_t b = M::r8((uint32_t)ctx->gpr[3] + 0x5E0);
    const uint32_t r = b == 1 || b == 2 || b == 3 || b == 6 ? 1 : 0;
    ctx->gpr[3] = r;
    M::w32((uint32_t)ctx->gpr[5], r);
}
template void d3_ExecIsPlayer<MemDirect>(ppu_context*);
template void d3_ExecIsPlayer<MemOverlay>(ppu_context*);
