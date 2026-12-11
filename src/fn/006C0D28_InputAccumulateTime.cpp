// D3FN 006C0D28 InputAccumulateTime ret=r3,f1 depth=2
// UPlayerInput slot 0x150 (input, &time, f1 = step): unless the step equals the constant at 006C0D18: its slot 0x15C
// asked about the name at 0x11C (one 64-bit register, its second word in r5 too); yes sets the top bit of 0x118, no
// clears it unless the name is the one at 006C0D20. Always: the time gains the step (fadds), 0x11C = 84, 0x120 = 0.
// f1 is left with the new time, as the original leaves it (a virtual slot: its callers are not all known).
// r3 is left with 84, the word put at 0x11C, as the original leaves it.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_InputAccumulateTime(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], acc = (uint32_t)ctx->gpr[4];
    const double step = ctx->fpr[1];
    if (step != (double)d3_rf<M>(0x006C0D18)) {
        const uint32_t code = M::r32(M::r32(M::r32(s) + 0x15C));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = s;
        ctx->gpr[4] = M::r64(s + 0x11C);
        ctx->gpr[5] = M::r32(s + 0x120);
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        const uint32_t w = M::r32(s + 0x118);
        if ((int32_t)ctx->gpr[3]) M::w32(s + 0x118, w | 0x80000000u);
        else if (M::r64(s + 0x11C) != M::r64(0x006C0D20)) M::w32(s + 0x118, w & 0x7FFFFFFFu);
    }
    const double t = ppud::adds((double)d3_rf<M>(acc), step);
    M::w32(s + 0x11C, 84);
    M::w32(s + 0x120, 0);
    d3_wf<M>(acc, (float)t);
    ctx->fpr[1] = t;
    ctx->gpr[3] = 84;
}
template void d3_InputAccumulateTime<MemDirect>(ppu_context*);
template void d3_InputAccumulateTime<MemOverlay>(ppu_context*);
