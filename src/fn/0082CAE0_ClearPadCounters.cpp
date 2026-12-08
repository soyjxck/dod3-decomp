// D3FN 0082CAE0 ClearPadCounters ret=none state=wip
// The halfword at 0x6C of each of the four 112-byte records at 01A28460 set to 0 where it is not already.
#include "cpu/decomp.h"

template <class M> void d3_ClearPadCounters(ppu_context* ctx)
{
    for (uint32_t a = 0x01A28460; a < 0x01A28460 + 4 * 112; a += 112)
        if (M::r16(a + 0x6C)) M::w16(a + 0x6C, 0);
}
template void d3_ClearPadCounters<MemDirect>(ppu_context*);
template void d3_ClearPadCounters<MemOverlay>(ppu_context*);
