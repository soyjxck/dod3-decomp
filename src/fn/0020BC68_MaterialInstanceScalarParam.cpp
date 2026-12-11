// D3FN 0020BC68 MaterialInstanceScalarParam ret=r3,f1 depth=2
// ULandscapeMaterialInstanceConstant slot 0x13C (GetScalarParameterValue: instance, 64-bit name, &value): 0 while the
// reentrancy flag (0x20000000 of 0x1E4) is set. The first of its scalar parameters (28 bytes each at 0x22C, count
// 0x230) with that name gives *value (its float at 8) and 1. Otherwise the parent's (0x1D0) slot 0x13C with the flag
// set around the call, or 0 without a parent. f1 is left holding the value found, or what the parent's call left,
// and is unchanged otherwise.
#include "cpu/decomp.h"

template <class M> void d3_MaterialInstanceScalarParam(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3], outp = (uint32_t)ctx->gpr[5];
    const uint64_t name = ctx->gpr[4];
    const uint32_t w = M::r32(m + 0x1E4);
    if (w >> 29 & 1) {
        ctx->gpr[3] = 0;
        return;
    }
    const int32_t n = (int32_t)M::r32(m + 0x230);
    const uint32_t data = M::r32(m + 0x22C), parent = M::r32(m + 0x1D0);
    for (int32_t i = 0; i < n; i++) {
        if (M::r64(data + (uint32_t)i * 28u) != name) continue;
        const uint32_t e = data + (uint32_t)i * 28u;
        if (!e) break;
        ctx->fpr[1] = (double)d3_rf<M>(e + 8);
        M::w32(outp, M::r32(e + 8));
        ctx->gpr[3] = 1;
        return;
    }
    if (!parent) {
        ctx->gpr[3] = 0;
        return;
    }
    M::w32(m + 0x1E4, w | 0x20000000u);
    const uint32_t code = M::r32(M::r32(M::r32(parent) + 0x13C));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[3] = parent;
    ctx->gpr[4] = name;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    M::w32(m + 0x1E4, M::r32(m + 0x1E4) & ~0x20000000u);
}
template void d3_MaterialInstanceScalarParam<MemDirect>(ppu_context*);
template void d3_MaterialInstanceScalarParam<MemOverlay>(ppu_context*);
