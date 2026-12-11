// D3FN 01486894 ExecIsInstallation ret=r3
// ASqex03GamePawn::execIsInstallation (pawn, stack, result): P_FINISH, then *result = 1 for forms (byte 0x5E0) 11..15,
// else 0.
#include "cpu/decomp.h"

template <class M> void d3_ExecIsInstallation(ppu_context* ctx)
{
    const uint32_t st = (uint32_t)ctx->gpr[4];
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    const uint32_t b = M::r8((uint32_t)ctx->gpr[3] + 0x5E0);
    M::w32((uint32_t)ctx->gpr[5], b >= 11 && b <= 15 ? 1 : 0);
    // Virtual slot target: the original leaves the form byte itself (zero-extended) in r3, not the result.
    ctx->gpr[3] = b;
}
template void d3_ExecIsInstallation<MemDirect>(ppu_context*);
template void d3_ExecIsInstallation<MemOverlay>(ppu_context*);
