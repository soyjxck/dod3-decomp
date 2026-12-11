// D3FN 0091D3C8 PawnManagerTimerSet ret=r3,f1
// ASqex03GamePawnManager slot 0x3D8: 1 unless its float at 0x240 equals the constant at 0008B6F0 (0); NaN gives 1.
#include "cpu/decomp.h"

template <class M> void d3_PawnManagerTimerSet(ppu_context* ctx)
{
    const float zero = d3_rf<M>(0x0008B6F0);
    ctx->gpr[3] = d3_rf<M>((uint32_t)ctx->gpr[3] + 0x240) == zero ? 0 : 1;
    ctx->fpr[1] = (double)zero;   // f1: the constant compared with, as the original leaves it
}
template void d3_PawnManagerTimerSet<MemDirect>(ppu_context*);
template void d3_PawnManagerTimerSet<MemOverlay>(ppu_context*);
