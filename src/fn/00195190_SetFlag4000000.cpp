// D3FN 00195190 SetFlag4000000 ret=none depth=2 state=wip
// UArrowComponent slot 0x248 (component, on): when on differs from bit 0x4000000 of 0x128, the bit is set to it and
// 0026D238 (component, on, flags, component) is called (the 00195358 form for another bit).
// D3ALSO 0026D238
#include "cpu/decomp.h"

template <class M> void d3_SetFlag4000000(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t on = (uint32_t)ctx->gpr[4];
    uint32_t w = M::r32(s + 0x128);
    if ((int32_t)on == (int32_t)(w >> 26 & 1)) return;
    w = (w & ~0x04000000u) | (on & 1) << 26;
    M::w32(s + 0x128, w);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[5] = w;
    ctx->gpr[6] = s;
    D3_CALL(M, ctx, 0026D238);
    ctx->gpr[1] = sp;
}
template void d3_SetFlag4000000<MemDirect>(ppu_context*);
template void d3_SetFlag4000000<MemOverlay>(ppu_context*);
