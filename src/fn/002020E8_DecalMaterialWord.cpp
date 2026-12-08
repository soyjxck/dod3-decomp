// D3FN 002020E8 DecalMaterialWord ret=r3 state=wip
// UDecalMaterial slot 0x178: the word at 0x1CC.
#include "cpu/decomp.h"

template <class M> void d3_DecalMaterialWord(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0x1CC);
}
template void d3_DecalMaterialWord<MemDirect>(ppu_context*);
template void d3_DecalMaterialWord<MemOverlay>(ppu_context*);
