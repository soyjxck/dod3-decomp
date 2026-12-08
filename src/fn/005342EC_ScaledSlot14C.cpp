// D3FN 005342EC ScaledSlot14C ret=f1 depth=2 state=wip
// (object) (4 callers): its virtual slot 0x14C's float times the scale at 0x448 (fmuls).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_ScaledSlot14C(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x14C));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->fpr[1] = ppud::muls(ctx->fpr[1], (double)d3_rf<M>(s + 0x448));
}
template void d3_ScaledSlot14C<MemDirect>(ppu_context*);
template void d3_ScaledSlot14C<MemOverlay>(ppu_context*);
