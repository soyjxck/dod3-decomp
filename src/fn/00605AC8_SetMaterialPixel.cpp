// D3FN 00605AC8 SetMaterialPixel ret=none depth=4
// A material pixel shader's parameters that do not change from mesh to mesh: (the shader's parameters, pixel shader,
// material context { material proxy, material, -, -, view, -, - }, is the scene's depth read). The material's uniform
// expressions (01217218), two view matrices, and the scene's textures (00702460 through 007028F0, here in C++).
#include "d3/scene_textures.h"

D3_LIFTED_DECL(00605AC8);

template <class M> void d3_SetMaterialPixel(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], shader = (uint32_t)ctx->gpr[4], x = (uint32_t)ctx->gpr[5];
    const uint32_t depth = (uint32_t)ctx->gpr[6];
    // textures of its own kind (a loop of virtual calls), a constant of the view's, and what scene_textures leaves:
    // in no recorded call
    if ((int32_t)M::r32(p + 0x68) > 0 || M::r16(p + 0x92) || !scene_textures::simple<M>(p + 0x70)) return D3_LIFTED(M, ctx, 00605AC8);
    const uint32_t rhi = M::r32(shader + 0x30);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x100;
    ctx->gpr[4] = rhi;
    ctx->gpr[5] = M::r32(M::r32(x + 4) + 0x68) + 204u;
    ctx->gpr[6] = x;
    ctx->gpr[7] = M::r32(x) + 8u;
    D3_CALL(M, ctx, 01217218);
    const uint32_t view = M::r32(x + 0x10);
    bool mark = pxc::set<M>(p + 0x10, 64, view + 816);
    mark |= pxc::set<M>(p + 0x14, 64, view + 464);
    if (mark) pxc::mark<M>();
    scene_textures::set<M>(ctx, p + 0x70, view, rhi, scene_textures::kState, scene_textures::kColour, depth);
    ctx->gpr[1] = sp;
}
template void d3_SetMaterialPixel<MemDirect>(ppu_context*);
template void d3_SetMaterialPixel<MemOverlay>(ppu_context*);
