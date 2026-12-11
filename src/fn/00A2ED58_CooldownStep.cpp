// D3FN 00A2ED58 CooldownStep ret=r3,f1 depth=2
// A virtual slot (self): byte 0x420 = byte 0x3B0; the timer 0x3A4 lowered by 0x43C (fsubs); 3 while above 0 (the
// constant at 0008B6F0). At 0, 0 without flag 0x40000000 of 0x41C; else byte 0x3B0 and the timer cleared and slot
// 0x4DC asked for an object: 0 when its 0x5EC's kind (0x114) is 1..7, 285 or 510..517, else 3. f1 as the original
// leaves it (a virtual slot): the lowered timer, or after the slot 0x4DC call (which gets it in f1) what that left.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_CooldownStep(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    M::w8(s + 0x420, M::r8(s + 0x3B0));
    const double v = ppud::subs((double)d3_rf<M>(s + 0x3A4), (double)d3_rf<M>(s + 0x43C));
    d3_wf<M>(s + 0x3A4, (float)v);
    ctx->fpr[1] = v;
    if (v > (double)d3_rf<M>(0x0008B6F0)) {
        ctx->gpr[3] = 3;
        return;
    }
    if (!(M::r32(s + 0x41C) >> 30 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    M::w8(s + 0x3B0, 0);
    M::w32(s + 0x3A4, 0);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x4DC));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const uint32_t r = (uint32_t)ctx->gpr[3];
    const uint32_t p = r ? M::r32(r + 0x5EC) : 0;
    if (!p) {
        ctx->gpr[3] = 3;
        return;
    }
    const int32_t k = (int32_t)M::r32(p + 0x114);
    ctx->gpr[3] = ((k >= 1 && k <= 7) || k == 285 || (k >= 510 && k <= 517)) ? 0 : 3;
}
template void d3_CooldownStep<MemDirect>(ppu_context*);
template void d3_CooldownStep<MemOverlay>(ppu_context*);
