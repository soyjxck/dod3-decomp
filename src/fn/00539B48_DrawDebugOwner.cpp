// D3FN 00539B48 DrawDebugOwner ret=none depth=2 state=wip
// (slot 0x8 of vtable 016A30D0): with 0xDC set, 00538B30 (its 4, the game's (0199B880) 0x160 + 472 or 0, colour
// 0xFF00FFFF, 1, 01A1C660).
// D3ALSO 00538B30
#include "cpu/decomp.h"

template <class M> void d3_DrawDebugOwner(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!M::r32(s + 0xDC)) return;
    const uint32_t g = M::r32(M::r32(0x0199B880) + 0x160);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = M::r32(s + 4);
    ctx->gpr[4] = g ? g + 472 : 0;
    ctx->gpr[5] = 0xFF00FFFFu;
    ctx->gpr[6] = 1;
    ctx->gpr[7] = 0x01A1C660;
    D3_CALL(M, ctx, 00538B30);
    ctx->gpr[1] = sp;
}
template void d3_DrawDebugOwner<MemDirect>(ppu_context*);
template void d3_DrawDebugOwner<MemOverlay>(ppu_context*);
