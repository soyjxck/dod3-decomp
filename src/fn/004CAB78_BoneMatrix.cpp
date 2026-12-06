// D3FN 004CAB78 BoneMatrix ret=none unused=v2 depth=1
// USkeletalMeshComponent::GetBoneMatrix(index): the bone's atom as a matrix, times the component's LocalToWorld. r3 (the
// place of the result) stays as it came: callers use it.
#include "d3/bone_matrix.h"

template <class M> void d3_BoneMatrix(ppu_context* ctx)
{
    d3bone::bone_matrix<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
}
template void d3_BoneMatrix<MemDirect>(ppu_context*);
template void d3_BoneMatrix<MemOverlay>(ppu_context*);
