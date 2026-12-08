// D3FN 002E6FFC DofTriovizEnabled ret=r3 depth=2 state=wip
// UDOFEffect slot 0x128 (effect, ...): with the stereo effect at 01A12DC8 set, whether 004E2940 (the arguments passed
// on) is set, else 0.
// D3ALSO 004E2940
#include "cpu/decomp.h"

template <class M> void d3_DofTriovizEnabled(ppu_context* ctx)
{
    if (!M::r32(0x01A12DC8)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    D3_CALL(M, ctx, 004E2940);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] ? 1 : 0;
}
template void d3_DofTriovizEnabled<MemDirect>(ppu_context*);
template void d3_DofTriovizEnabled<MemOverlay>(ppu_context*);
