// D3FN 0055FC90 SkelProxyDrawSection ret=none unused=r3,f1 depth=3
// FSkeletalMeshSceneProxy::DrawDynamicElementsSection. A section whose triangles are sorted goes to the lifted body.
#include "d3/skel_proxy.h"
D3_LIFTED_DECL(0055FC90);

template <class M> void d3_SkelProxyDrawSection(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t self = (uint32_t)ctx->gpr[3], section = (uint32_t)ctx->gpr[9], info = M::r32((uint32_t)sp + 0x74);
    if (d3_skel_hidden<M>(M::r32(self + 0x9C), (uint32_t)ctx->gpr[8], info)) return;
    if (M::r8(section + 0xC) == 5) {
        D3_LIFTED(M, ctx, 0055FC90);
        return;
    }
    d3_skel_draw_section<M>(ctx, self, (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7], ctx->gpr[8],
                            section, (uint32_t)ctx->gpr[10], info, sp);
}
template void d3_SkelProxyDrawSection<MemDirect>(ppu_context*);
template void d3_SkelProxyDrawSection<MemOverlay>(ppu_context*);
