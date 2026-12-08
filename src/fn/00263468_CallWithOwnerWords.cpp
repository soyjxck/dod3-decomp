// D3FN 00263468 CallWithOwnerWords ret=none depth=2 state=wip
// (a, b, c, d, e, -, g) (43 callers): 00263254 (a, b, c's 0x2C or 0, d's 0x30 or 0, e, 0, g, c), then 008B3D00 with
// the registers as that leaves them.
// D3ALSO 00263254 008B3D00
#include "cpu/decomp.h"

template <class M> void d3_CallWithOwnerWords(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[5], d = (uint32_t)ctx->gpr[6];
    ctx->gpr[10] = c;
    ctx->gpr[5] = c ? M::r32(c + 0x2C) : 0;
    ctx->gpr[6] = d ? M::r32(d + 0x30) : 0;
    ctx->gpr[8] = 0;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    D3_CALL(M, ctx, 00263254);
    D3_CALL(M, ctx, 008B3D00);
    ctx->gpr[1] = sp;
}
template void d3_CallWithOwnerWords<MemDirect>(ppu_context*);
template void d3_CallWithOwnerWords<MemOverlay>(ppu_context*);
