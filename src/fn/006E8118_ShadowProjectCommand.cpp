// D3FN 006E8118 ShadowProjectCommand ret=r3 depth=2 state=wip
// vt_016CB678 slot 0x8, a render command's Execute (command): on its object (0x10) 0060C5C8, 0060BBC4 (object,
// command + 0x20, 0), 0018E7A0 (object's 4, command + 0x20, f1 = 0xBC), the seven words 0xA0..0xB8 copied to the
// object's 0x3C..0x54, 0060AC10. Returns the command's size, 208.
// D3ALSO 0060C5C8 0060BBC4 0018E7A0 0060AC10
#include "cpu/decomp.h"

template <class M> void d3_ShadowProjectCommand(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(s + 0x10);
    D3_CALL(M, ctx, 0060C5C8);
    ctx->gpr[3] = M::r32(s + 0x10);
    ctx->gpr[4] = s + 0x20;
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 0060BBC4);
    ctx->gpr[3] = M::r32(M::r32(s + 0x10) + 4);
    ctx->gpr[4] = s + 0x20;
    ctx->fpr[1] = (double)d3_rf<M>(s + 0xBC);
    D3_CALL(M, ctx, 0018E7A0);
    const uint32_t o = M::r32(s + 0x10);
    for (uint32_t k = 0; k < 28; k += 4) M::w32(o + 0x3C + k, M::r32(s + 0xA0 + k));
    ctx->gpr[3] = M::r32(s + 0x10);
    D3_CALL(M, ctx, 0060AC10);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 208;
}
template void d3_ShadowProjectCommand<MemDirect>(ppu_context*);
template void d3_ShadowProjectCommand<MemOverlay>(ppu_context*);
