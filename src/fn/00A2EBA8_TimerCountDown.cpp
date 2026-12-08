// D3FN 00A2EBA8 TimerCountDown ret=r3 state=wip
// (object): its timer (0x3A4) less the step (0x43C), the byte at 0x420 cleared; 2 while the timer is still above the
// constant at 0008B6F0, else 0. The subtraction as the lifted fsubs computes it.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_TimerCountDown(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double t = ppud::subs((double)d3_rf<M>(s + 0x3A4), (double)d3_rf<M>(s + 0x43C));
    M::w8(s + 0x420, 0);
    d3_wf<M>(s + 0x3A4, (float)t);
    ctx->fpr[1] = t;
    ctx->gpr[3] = t > (double)d3_rf<M>(0x0008B6F0) ? 2 : 0;
}
template void d3_TimerCountDown<MemDirect>(ppu_context*);
template void d3_TimerCountDown<MemOverlay>(ppu_context*);
