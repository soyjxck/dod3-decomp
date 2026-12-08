// D3FN 00545CEC SkelSetComponentMatrix ret=none depth=2 state=wip
// USkeletalMeshComponent slot 0x128 (component, matrix): the base class's (001924D4) unless both 0x388 and 0x29C are set.
// D3ALSO 001924D4
#include "cpu/decomp.h"

template <class M> void d3_SkelSetComponentMatrix(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0x388) && M::r32(s + 0x29C)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    D3_CALL(M, ctx, 001924D4);
    ctx->gpr[1] = sp;
}
template void d3_SkelSetComponentMatrix<MemDirect>(ppu_context*);
template void d3_SkelSetComponentMatrix<MemOverlay>(ppu_context*);
