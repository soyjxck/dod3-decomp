// D3FN 01575144 FlagSetByteClear ret=r3 state=wip
// (object): 1 when flag 4 of 0x10 is set and the byte at 0x120 is 0, else 0.
#include "cpu/decomp.h"

template <class M> void d3_FlagSetByteClear(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (M::r32(s + 0x10) & 4) && !M::r8(s + 0x120) ? 1 : 0;
}
template void d3_FlagSetByteClear<MemDirect>(ppu_context*);
template void d3_FlagSetByteClear<MemOverlay>(ppu_context*);
