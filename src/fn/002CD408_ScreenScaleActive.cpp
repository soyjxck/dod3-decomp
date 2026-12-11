// D3FN 002CD408 ScreenScaleActive ret=r3 unused=f1
// (object) (5 callers): 1 when 0x35C is set, its scale (0x358) is below the constant at 002CD400 and 0x420 is 0;
// else 0 (a NaN scale passes the compare).
#include "cpu/decomp.h"

template <class M> void d3_ScreenScaleActive(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    if (!M::r32(s + 0x35C)) return;
    const float f = d3_rf<M>(s + 0x358), k = d3_rf<M>(0x002CD400);
    if (f > k || f == k || M::r32(s + 0x420)) return;
    ctx->gpr[3] = 1;
}
template void d3_ScreenScaleActive<MemDirect>(ppu_context*);
template void d3_ScreenScaleActive<MemOverlay>(ppu_context*);
