// D3FN 0020A460 MaterialInstanceGetMaterial ret=r3 depth=2 state=wip
// UMaterialInstance slot 0x1DC (GetMaterial) (2 classes): 0 while its reentrancy flag (0x20000000 of 0x1E4) is set;
// else its own material (0x1D4) when set, else its parent's (0x1D0) GetMaterial with the flag set around the call,
// else 0. The flags word is written back in every case, as the original does. The parent's GetMaterial is
// this function or UDecalMaterial's (00F7E180), listed for the check.
// D3ALSO 0020A460 00F7E180
#include "cpu/decomp.h"

template <class M> void d3_MaterialInstanceGetMaterial(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3];
    uint32_t w = M::r32(m + 0x1E4);
    if (w >> 29 & 1) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t own = M::r32(m + 0x1D4);
    w |= 0x20000000u;
    if (own) {
        M::w32(m + 0x1E4, w & ~0x20000000u);
        ctx->gpr[3] = own;
        return;
    }
    const uint32_t parent = M::r32(m + 0x1D0);
    if (!parent) {
        M::w32(m + 0x1E4, w & ~0x20000000u);
        ctx->gpr[3] = 0;
        return;
    }
    M::w32(m + 0x1E4, w);
    const uint32_t code = M::r32(M::r32(M::r32(parent) + 0x1DC));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = parent;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    M::w32(m + 0x1E4, M::r32(m + 0x1E4) & ~0x20000000u);
}
template void d3_MaterialInstanceGetMaterial<MemDirect>(ppu_context*);
template void d3_MaterialInstanceGetMaterial<MemOverlay>(ppu_context*);
