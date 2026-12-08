// D3FN 000C4858 EitherGlobalSet ret=r3 state=wip
// (2 callers): 1 when the word at 01A0C2AC or the one at 01A0C2B4 is set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_EitherGlobalSet(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32(0x01A0C2AC) || M::r32(0x01A0C2B4) ? 1 : 0;
}
template void d3_EitherGlobalSet<MemDirect>(ppu_context*);
template void d3_EitherGlobalSet<MemOverlay>(ppu_context*);
