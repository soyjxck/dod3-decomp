// D3FN 011FD68C InteractionSetNamed ret=r3 depth=2
// UInteraction slot 0x128 (interaction, f1 = value): unless its 0x14 is set without flag 0x20000 of that one's 0x2C:
// 000C8ED4 (it, the name at 01A16C14 as one 64-bit register, 0), then its slot 0x100 (it, that, &value in the frame,
// 0). A virtual slot, so it hands back the original's r3: 0 (the clear flag bit) when it does nothing, else what
// slot 0x100 returned.
// D3ALSO 000C8ED4
#include "cpu/decomp.h"

template <class M> void d3_InteractionSetNamed(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(s + 0x14);
    if (w && !(M::r32(w + 0x2C) & 0x20000u)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x80);
    d3_wf<M>(fr + 0x70, (float)ctx->fpr[1]);
    ctx->gpr[1] = fr;
    ctx->gpr[4] = M::r64(0x01A16C14);
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 000C8ED4);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x100));
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[3] = s;
    ctx->gpr[5] = fr + 0x70;
    ctx->gpr[6] = 0;
    ctx->gpr[7] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_InteractionSetNamed<MemDirect>(ppu_context*);
template void d3_InteractionSetNamed<MemOverlay>(ppu_context*);
