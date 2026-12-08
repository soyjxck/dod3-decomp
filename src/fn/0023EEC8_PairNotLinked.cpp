// D3FN 0023EEC8 PairNotLinked ret=r3 depth=2 state=wip
// (slot 0xC of vtable 01655C90): 1 when both 0x58 and 0xC4 are set and the word at 0199E7C8 is 0 (008BC190 reads only
// that), else 0.
#include "cpu/decomp.h"

template <class M> void d3_PairNotLinked(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(s + 0x58);
    if (!a || !M::r32(s + 0xC4)) {
        ctx->gpr[3] = 0;
        return;
    }
    ctx->gpr[4] = a;
    ctx->gpr[3] = M::r32(0x0199E7C8) == 0 ? 1 : 0;   // 008BC190 inlined: it only loads this word
}
template void d3_PairNotLinked<MemDirect>(ppu_context*);
template void d3_PairNotLinked<MemOverlay>(ppu_context*);
