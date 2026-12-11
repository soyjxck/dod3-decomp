// D3FN 01163A08 CompareByWeightThenSet ret=r3,f1
// (a, b): a sort's comparison: -1 when a's float at 0x20 is below b's, 1 when above; when neither (equal or NaN), by
// the words at 0x48: set before unset, -1 / 1, else 0. Called through a pointer, so it also hands back the original's
// f1: b's float at 0x20, on every path.
#include "cpu/decomp.h"

template <class M> void d3_CompareByWeightThenSet(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4];
    const float fa = d3_rf<M>(a + 0x20), fb = d3_rf<M>(b + 0x20);
    int64_t r;
    if (fa < fb) r = -1;
    else if (fa > fb) r = 1;
    else {
        const bool sa = M::r32(a + 0x48) != 0, sb = M::r32(b + 0x48) != 0;
        r = sa && !sb ? -1 : !sa && sb ? 1 : 0;
    }
    ctx->gpr[3] = (uint64_t)r;
    ctx->fpr[1] = (double)fb;
}
template void d3_CompareByWeightThenSet<MemDirect>(ppu_context*);
template void d3_CompareByWeightThenSet<MemOverlay>(ppu_context*);
