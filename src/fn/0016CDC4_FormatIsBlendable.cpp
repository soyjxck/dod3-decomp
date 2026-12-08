// D3FN 0016CDC4 FormatIsBlendable ret=r3 state=wip
// (kind) (160 callers): 0 for kinds 0, 1, 6 and 8, else 1.
#include "cpu/decomp.h"

template <class M> void d3_FormatIsBlendable(ppu_context* ctx)
{
    const int32_t k = (int32_t)ctx->gpr[3];
    ctx->gpr[3] = k == 0 || k == 1 || k == 6 || k == 8 ? 0 : 1;
}
template void d3_FormatIsBlendable<MemDirect>(ppu_context*);
template void d3_FormatIsBlendable<MemOverlay>(ppu_context*);
