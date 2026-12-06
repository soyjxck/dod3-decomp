// D3FN 0061DC70 VisibilityTree ret=none unused=r3,f1,v2 depth=5
// What each view sees: the scene's octree is walked, nodes outside every frustum are left out, and the primitives in
// the others are looked at one by one (0061DB80).
#include "d3/visibility.h"

D3_LIFTED_DECL(0061DC70);

template <class M> void d3_VisibilityTree(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1], R = ctx->gpr[3];
    if (!M::r8(0x01A24378)) return D3_LIFTED(M, ctx, 0061DC70);             // the first time of all
    const uint32_t variable = M::r32(0x01A24380);
    ctx->gpr[1] = sp - 0x230;
    ctx->gpr[3] = variable;
    vis::vcall<M>(ctx, variable, 0x14);
    const bool wanted = (uint32_t)ctx->gpr[3] != 0;                         // the setting AllowHierarchicalCulling
    if (wanted) vis::tree<M>(ctx, sp - 0x230, (uint32_t)R);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = R;
    if (!wanted) D3_LIFTED(M, ctx, 0061DC70);
}
template void d3_VisibilityTree<MemDirect>(ppu_context*);
template void d3_VisibilityTree<MemOverlay>(ppu_context*);
