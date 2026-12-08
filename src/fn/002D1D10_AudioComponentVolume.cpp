// D3FN 002D1D10 AudioComponentVolume ret=f1 depth=2 state=wip
// UAudioComponent slot 0x170: the cached value at 0x98 of the object at 0x58 (0, the constant at 0008B6F0, when
// there is no object). When the cache equals 0 and the object has an owner (0x4C), the owner's virtual 0x130 is called
// (with the caller's TOC, as the original does) and its result cached and returned.
#include "cpu/decomp.h"

template <class M> void d3_AudioComponentVolume(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x58);
    if (!o) {
        ctx->fpr[1] = (double)d3_rf<M>(0x0008B6F0);
        return;
    }
    const float v = d3_rf<M>(o + 0x98);
    ctx->fpr[1] = (double)v;
    if (!(v == d3_rf<M>(0x0008B6F0))) return;
    const uint32_t c = M::r32(o + 0x4C);
    if (!c) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = c;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(c) + 0x130)));
    ctx->gpr[1] = sp;
    d3_wf<M>(o + 0x98, (float)ctx->fpr[1]);
}
template void d3_AudioComponentVolume<MemDirect>(ppu_context*);
template void d3_AudioComponentVolume<MemOverlay>(ppu_context*);
