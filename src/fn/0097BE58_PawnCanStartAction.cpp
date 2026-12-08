// D3FN 0097BE58 PawnCanStartAction ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0xA10 (pawn): 0 with 0x2D6C set, when 0x5D4's slot 0x12C (0) is above the constant at
// 0014C060 (not for a NaN), with flag 0x00100000 of 0xB0, when its slot 0xA28 answers for 3, 5, 4 or 1, or its slot
// 0xD10 does; then 1 without a 0x460, else 0 when the 0x460's slot 0x3E4 answers, else whether its slot 0x50C does.
#include "cpu/decomp.h"

template <class M> void d3_PawnCanStartAction(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const auto vcall = [&](uint32_t obj, uint32_t slot, int arg) {
        const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
        ctx->gpr[3] = obj;
        if (arg >= 0) {
            ctx->gpr[4] = (uint32_t)arg;
            ctx->gpr[5] = code;
        } else ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t r = 0;
    ctx->gpr[1] = sp - 0x80;
    do {
        if (M::r32(p + 0x2D6C)) break;
        vcall(M::r32(p + 0x5D4), 0x12C, 0);
        if (ctx->fpr[1] > (double)d3_rf<M>(0x0014C060)) break;
        if (M::r32(p + 0xB0) >> 20 & 1) break;
        if (vcall(p, 0xA28, 3) || vcall(p, 0xA28, 5) || vcall(p, 0xA28, 4) || vcall(p, 0xA28, 1)) break;
        if (vcall(p, 0xD10, -1)) break;
        if (!M::r32(p + 0x460)) {
            r = 1;
            break;
        }
        if (vcall(M::r32(p + 0x460), 0x3E4, -1)) break;
        r = vcall(M::r32(p + 0x460), 0x50C, -1) ? 1 : 0;
    } while (0);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = r;
}
template void d3_PawnCanStartAction<MemDirect>(ppu_context*);
template void d3_PawnCanStartAction<MemOverlay>(ppu_context*);
