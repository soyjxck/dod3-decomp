// D3FN 014866EC ExecIsPlayerDragon ret=none state=wip
// ASqex03GamePawn::execIsPlayerDragon (pawn, stack, result): the script's code pointer (0x18) past the parameter end,
// and *result = 1 when the pawn's kind byte (0x5E0) is 2 or 3, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ExecIsPlayerDragon(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4];
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    const uint32_t k = M::r8(p + 0x5E0);
    const uint32_t v = k == 2 || k == 3 ? 1 : 0;
    M::w32((uint32_t)ctx->gpr[5], v);
    ctx->gpr[3] = v;
}
template void d3_ExecIsPlayerDragon<MemDirect>(ppu_context*);
template void d3_ExecIsPlayerDragon<MemOverlay>(ppu_context*);
