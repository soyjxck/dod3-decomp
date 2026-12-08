// D3FN 00550524 SkelMeshBoneAt ret=r3 state=wip
// USkeletalMeshComponent slot 0x288 (component, index): its own entry (0x1D8, count 0x1DC) when set, else its
// parent's (0x1E4 -> 0x58, count 0x5C), else 0.
#include "cpu/decomp.h"

template <class M> void d3_SkelMeshBoneAt(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t i = (int32_t)ctx->gpr[4];
    if (i < (int32_t)M::r32(s + 0x1DC)) {
        const uint32_t v = M::r32(M::r32(s + 0x1D8) + (uint32_t)i * 4u);
        if (v) {
            ctx->gpr[3] = v;
            return;
        }
    }
    const uint32_t p = M::r32(s + 0x1E4);
    uint32_t r = 0;
    if (p && i < (int32_t)M::r32(p + 0x5C)) r = M::r32(M::r32(p + 0x58) + (uint32_t)i * 4u);
    ctx->gpr[3] = r;
}
template void d3_SkelMeshBoneAt<MemDirect>(ppu_context*);
template void d3_SkelMeshBoneAt<MemOverlay>(ppu_context*);
