// D3FN 00765E78 MakeShadowDepthPolicy ret=none unused=r3,f1 depth=3
// Makes a shadow depth policy (shadow_depth.h): (policy, vertex factory, material proxy, material, what is drawn does not move,
// option, the shadow's bits 26 and 27; on the stack: fades, force two-sided, the mesh's bit 30, a point light at once).
#include "d3/shadow_depth.h"

D3_LIFTED_DECL(00765E78);

template <class M> void d3_MakeShadowDepthPolicy(ppu_context* ctx)
{
    const uint32_t at = (uint32_t)ctx->gpr[1];
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xC0;
    const uint32_t policy = (uint32_t)ctx->gpr[3], factory = (uint32_t)ctx->gpr[4], proxy = (uint32_t)ctx->gpr[5], material = (uint32_t)ctx->gpr[6];
    const uint32_t still = (uint32_t)ctx->gpr[7];
    // (the bits are told from whole words: the original is called with 0 and 1 only)
    if (M::r32(material) != mesh_policy::kMaterialVtable || still > 1) return D3_LIFTED(M, ctx, 00765E78);
    shadow_depth::make<M>(ctx, frame, policy, factory, proxy, material, still, (uint32_t)ctx->gpr[8], (uint32_t)ctx->gpr[9], (uint32_t)ctx->gpr[10],
                          M::r32(at + 0x74), M::r32(at + 0x7C) != 0, M::r32(at + 0x84), M::r32(at + 0x8C));
    ctx->gpr[1] = sp;
}
template void d3_MakeShadowDepthPolicy<MemDirect>(ppu_context*);
template void d3_MakeShadowDepthPolicy<MemOverlay>(ppu_context*);
