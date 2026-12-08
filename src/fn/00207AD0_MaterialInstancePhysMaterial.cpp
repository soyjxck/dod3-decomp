// D3FN 00207AD0 MaterialInstancePhysMaterial ret=r3 depth=2 state=wip
// UMaterialInstance slot 0x16C (2 classes): while its reentrancy flag (0x20000000 of 0x1E4) is set, the engine's
// default (01999164 -> 0xE8); else its parent's (0x1D0) slot 0x16C with the flag set around the call, or without a
// parent the engine's default (0 without an engine). The flags word is written as the original writes it. The
// parent's slot is this function, UDecalMaterial's (00200160) or UMaterialInterface's (00F7D4D4), listed for the check.
// D3ALSO 00207AD0 00200160 00F7D4D4
#include "cpu/decomp.h"

template <class M> void d3_MaterialInstancePhysMaterial(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3];
    uint32_t w = M::r32(m + 0x1E4);
    if (w >> 29 & 1) {
        ctx->gpr[3] = M::r32(M::r32(0x01999164) + 0xE8);
        return;
    }
    w |= 0x20000000u;
    const uint32_t p = M::r32(m + 0x1D0);
    M::w32(m + 0x1E4, w);
    if (p) {
        const uint32_t code = M::r32(M::r32(M::r32(p) + 0x16C));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        M::w32(m + 0x1E4, M::r32(m + 0x1E4) & ~0x20000000u);
        return;
    }
    const uint32_t g = M::r32(0x01999164);
    const uint32_t r = g ? M::r32(g + 0xE8) : 0;
    M::w32(m + 0x1E4, w & ~0x20000000u);
    ctx->gpr[3] = r;
}
template void d3_MaterialInstancePhysMaterial<MemDirect>(ppu_context*);
template void d3_MaterialInstancePhysMaterial<MemOverlay>(ppu_context*);
