// D3FN 00763F88 RequestDefaultView ret=none depth=2 state=wip
// (object) (1 caller): while the word at 01A12E24 is set, 008B3818 (its 0x430, 1, a frame block { 0, -1, -1, -1, -1,
// 0 } the callee reads).
// D3ALSO 008B3818
#include "cpu/decomp.h"

template <class M> void d3_RequestDefaultView(ppu_context* ctx)
{
    if (!M::r32(0x01A12E24)) return;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x90);
    static const uint32_t kBlock[6] = { 0, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0 };
    for (uint32_t k = 0; k < 6; k++) M::w32(fr + 0x70 + k * 4, kBlock[k]);
    ctx->gpr[1] = fr;
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0x430);
    ctx->gpr[4] = 1;
    ctx->gpr[5] = fr + 0x70;
    ctx->gpr[6] = 0;
    ctx->gpr[7] = 0xFFFFFFFFFFFFFFFFull;
    D3_CALL(M, ctx, 008B3818);
    ctx->gpr[1] = sp;
}
template void d3_RequestDefaultView<MemDirect>(ppu_context*);
template void d3_RequestDefaultView<MemOverlay>(ppu_context*);
