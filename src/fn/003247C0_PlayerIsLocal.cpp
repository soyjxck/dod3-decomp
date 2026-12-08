// D3FN 003247C0 PlayerIsLocal ret=r3 depth=2 state=wip
// APlayerController slot 0x388: 1 when its player (0x34C) is a ULocalPlayer (the class at 0199B028, filled on first use
// by 004B4210 ('Engine') and 004B4068; d3/cast.h), else 0; 0 without a player.
// D3ALSO 004B4210 004B4068
#include "d3/cast.h"

template <class M> void d3_PlayerIsLocal(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[3] + 0x34C);
    if (!p) {
        ctx->gpr[3] = 0;
        return;
    }
    uint32_t cls = M::r32(0x0199B028);
    if (!cls) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 004B4210);
        M::w32(0x0199B028, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 004B4068);
        ctx->gpr[1] = sp;
        cls = M::r32(0x0199B028);
    }
    ctx->gpr[3] = d3cast::to<M>(p, cls) ? 1 : 0;
}
template void d3_PlayerIsLocal<MemDirect>(ppu_context*);
template void d3_PlayerIsLocal<MemOverlay>(ppu_context*);
