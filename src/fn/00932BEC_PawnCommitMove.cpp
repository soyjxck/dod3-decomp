// D3FN 00932BEC PawnCommitMove ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x534 (21 classes): with a pending move (0x678), its seven words become the current ones
// (0x65C..), the state words cleared (two flag bits of 0x6A0 too) and its slot 0x538 called; with flag 0x80000000 of
// 0x634 then set, 0x638 / 0x63C replace 0x660 / 0x664. Always: that flag cleared and 0x638 / 0x63C set to -1.0.
#include "cpu/decomp.h"

template <class M> void d3_PawnCommitMove(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t mv = M::r32(s + 0x678);
    uint32_t w = M::r32(s + 0x634);
    if (mv) {
        for (uint32_t k = 0; k < 7; k++) M::w32(s + 0x65C + k * 4, M::r32(s + 0x678 + k * 4));
        const uint32_t f = M::r32(s + 0x6A0) & 0x1FFFFFFFu;
        M::w32(s + 0x694, 0);
        M::w32(s + 0x6A0, f);
        M::w8(s + 0x6A4, 0);
        M::w32(s + 0x698, 0);
        M::w32(s + 0x6A8, 0);
        M::w32(s + 0x69C, 0);
        M::w32(s + 0x6AC, 0);
        const uint32_t code = M::r32(M::r32(M::r32(s) + 0x538));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = s;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);   // f1 is left as the slot leaves it, unless replaced below
        ctx->gpr[1] = sp;
        w = M::r32(s + 0x634);
        if (w >> 31) {
            const float z = d3_rf<M>(s + 0x63C);
            d3_wf<M>(s + 0x664, z);
            d3_wf<M>(s + 0x660, d3_rf<M>(s + 0x638));
            ctx->fpr[1] = (double)z;
        }
    }
    // r3 = 0x634 with its flag cleared, as stored; f1 as it came in when no move was pending
    ctx->gpr[3] = w & 0x7FFFFFFFu;
    M::w32(s + 0x634, w & 0x7FFFFFFFu);
    M::w32(s + 0x638, 0xBF800000u);
    M::w32(s + 0x63C, 0xBF800000u);
}
template void d3_PawnCommitMove<MemDirect>(ppu_context*);
template void d3_PawnCommitMove<MemOverlay>(ppu_context*);
