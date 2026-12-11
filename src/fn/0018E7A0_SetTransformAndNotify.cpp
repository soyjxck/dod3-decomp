// D3FN 0018E7A0 SetTransformAndNotify ret=none unused=v2 depth=2
// (object, matrix, f1) (3 callers): the matrix (four aligned quadwords, all read before any is written) to 0x10, f1 to
// 0x50, then the object's virtual 0x40 called (with the caller's TOC and r4 = its code, as in the original).
#include "cpu/decomp.h"

template <class M> void d3_SetTransformAndNotify(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4];
    uint32_t q[16];
    for (uint32_t k = 0; k < 16; k++) q[k] = M::r32(((m + (k >> 2) * 16) & ~15u) + (k & 3) * 4);
    for (uint32_t k = 0; k < 16; k++) M::w32(((o + 16 + (k >> 2) * 16) & ~15u) + (k & 3) * 4, q[k]);
    d3_wf<M>(o + 0x50, (float)ctx->fpr[1]);
    const uint32_t code = M::r32(M::r32(M::r32(o) + 0x40));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_SetTransformAndNotify<MemDirect>(ppu_context*);
template void d3_SetTransformAndNotify<MemOverlay>(ppu_context*);
