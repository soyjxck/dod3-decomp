// D3FN 00207A88 MaterialInstanceParentSlot1B0 ret=r3 depth=2 state=wip
// UMaterialInstance slot 0x1B0 (2 classes): its parent's (0x1D0) slot 0x1B0, or 0 without a parent.
#include "cpu/decomp.h"

template <class M> void d3_MaterialInstanceParentSlot1B0(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[3] + 0x1D0);
    if (!p) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x1B0));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = p;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_MaterialInstanceParentSlot1B0<MemDirect>(ppu_context*);
template void d3_MaterialInstanceParentSlot1B0<MemOverlay>(ppu_context*);
