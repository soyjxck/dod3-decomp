// D3FN 003176D8 CameraActorUpdate ret=none depth=2 state=wip
// UCameraActor slot 0x330 (3 classes): AActor's (002E3748), then its camera component (0x32C), when it has one, takes
// the field of view (0x1D0 -> 0x1DC), near and far planes 10 and 1000 (0x1E4, 0x1E8) and the aspect ratio (0x1CC ->
// 0x1E0), the component read again before each store as the original does.
// D3ALSO 002E3748
#include "cpu/decomp.h"

template <class M> void d3_CameraActorUpdate(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    D3_CALL(M, ctx, 002E3748);
    ctx->gpr[1] = sp;
    if (!M::r32(s + 0x32C)) return;
    M::w32(M::r32(s + 0x32C) + 0x1DC, M::r32(s + 0x1D0));
    M::w32(M::r32(s + 0x32C) + 0x1E4, 0x41200000u);
    const uint32_t c = M::r32(s + 0x32C);
    M::w32(c + 0x1E8, 0x447A0000u);
    M::w32(c + 0x1E0, M::r32(s + 0x1CC));
}
template void d3_CameraActorUpdate<MemDirect>(ppu_context*);
template void d3_CameraActorUpdate<MemOverlay>(ppu_context*);
