// D3FN 009AC960 GaugeOverflowCall ret=f1 depth=2
// (slot 0x0 of vtable 01611DD4) (pawn): its slot 0xB30 when its gauge (0x5A4) is not at most the constant at 0014C060
// or bit 0x2000 of its class data's (0x5EC) 0x140 is set (registers as the original leaves them).
#include "cpu/decomp.h"

template <class M> void d3_GaugeOverflowCall(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double c = (double)d3_rf<M>(0x0014C060), g = (double)d3_rf<M>(s + 0x5A4);
    const uint32_t over = g < c || g == c ? 0 : 1;
    const uint32_t vt = M::r32(s);
    ctx->fpr[1] = c;   // f1 = the constant when nothing is called, else what slot 0xB30 hands back
    if (!(M::r32(M::r32(s + 0x5EC) + 0x140) >> 13 & 1) && !over) return;
    const uint32_t code = M::r32(M::r32(vt + 0xB30));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = code;
    ctx->gpr[5] = vt;
    ctx->gpr[6] = over;
    ctx->fpr[2] = g;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_GaugeOverflowCall<MemDirect>(ppu_context*);
template void d3_GaugeOverflowCall<MemOverlay>(ppu_context*);
