// D3FN 01128C00 InitTrackState ret=none state=wip
// (state, f1, owner) (5 callers): owner to 0, f1 to 0x20, -1 to 0x24 and 0x44, every other word up to 0x48 zero.
#include "cpu/decomp.h"

template <class M> void d3_InitTrackState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    M::w32(s, (uint32_t)ctx->gpr[5]);
    for (uint32_t k = 4; k < 0x20; k += 4) M::w32(s + k, 0);
    d3_wf<M>(s + 0x20, (float)ctx->fpr[1]);
    M::w32(s + 0x24, 0xFFFFFFFFu);
    for (uint32_t k = 0x28; k < 0x44; k += 4) M::w32(s + k, 0);
    M::w32(s + 0x44, 0xFFFFFFFFu);
    M::w32(s + 0x48, 0);
}
template void d3_InitTrackState<MemDirect>(ppu_context*);
template void d3_InitTrackState<MemOverlay>(ppu_context*);
