// D3FN 00195154 SetComponentFlag27 ret=none depth=2 state=wip
// UArrowComponent slot 0x244 (60 classes) (component, value): when bit 27 of the flags at 0x128 differs from value (the
// whole word compared), the bit takes value's bit 0 and 0026D238 (component, value) is called.
// D3ALSO 0026D238
#include "cpu/decomp.h"

template <class M> void d3_SetComponentFlag27(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    uint32_t w = M::r32(c + 0x128);
    if ((w >> 27 & 1) == v) return;
    w = (w & ~0x08000000u) | (v & 1) << 27;
    M::w32(c + 0x128, w);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[5] = w;
    ctx->gpr[6] = c;
    D3_CALL(M, ctx, 0026D238);
    ctx->gpr[1] = sp;
}
template void d3_SetComponentFlag27<MemDirect>(ppu_context*);
template void d3_SetComponentFlag27<MemOverlay>(ppu_context*);
