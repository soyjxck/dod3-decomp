// D3FN 006096B0 MakeDepthPolicy ret=none unused=r3 depth=4
// Makes the drawing policy of the pass that draws depth alone: (policy, vertex factory, material proxy, material, override,
// -, keep). What 00605E5C does, then which shaders: the material's own where it cuts holes or moves vertices, else the
// default material's.
#include "d3/gcm.h"             // D3_LIFTED
#include "d3/material_lookup.h"
#include "d3/mesh_policy.h"
#include "d3/mesh_shader.h"

D3_LIFTED_DECL(006096B0);

namespace {
enum : uint32_t {
    kPixel = 0x01AE7180, kPixelKeep = 0x01A22EDC, kPixelPlain = 0x01AE7228, kVertex = 0x01AE70D8,     // shader types
    kEngine = 0x01999164,
    kBias = 0x0008B6F0,
};
template <class M> inline uint32_t vcall(ppu_context* ctx, uint32_t o, uint32_t slot)
{
    ctx->gpr[3] = o;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(o) + slot)));
    return (uint32_t)ctx->gpr[3];
}
// The shader of this type for the vertex factory (its type: virtual slot 0x28).
template <class M> inline uint32_t shader(ppu_context* ctx, uint32_t material, uint32_t type, uint32_t factory)
{
    const uint32_t ft = vcall<M>(ctx, factory, 0x28);
    if (const uint32_t s = mesh_shader::find<M>(material, type, ft)) return s;
    ctx->gpr[3] = material;
    ctx->gpr[4] = type;
    ctx->gpr[5] = ft;
    D3_CALL(M, ctx, 0016CDF4);
    return (uint32_t)ctx->gpr[3];
}
}  // namespace

template <class M> void d3_MakeDepthPolicy(ppu_context* ctx)
{
    const uint32_t policy = (uint32_t)ctx->gpr[3], factory = (uint32_t)ctx->gpr[4], material = (uint32_t)ctx->gpr[6];
    const bool own = (uint32_t)ctx->gpr[7] != 0, pixel = (uint32_t)ctx->gpr[8] != 0, keep = (uint32_t)ctx->gpr[9] != 0;
    if (!mesh_policy::make<M>(policy, factory, (uint32_t)ctx->gpr[5], material, false, false, d3_rf<M>(kBias), keep))
        return D3_LIFTED(M, ctx, 006096B0);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const uint32_t owner = M::r32(material + mesh_policy::kOwner);
    bool holes = own;
    if (!own) {         // 00187328
        holes = M::r32(material + 0xA0) && M::r32(material + 0x9C) == 1 ? M::r32(material + 0xA4) != 0 : M::r32(owner + 0x628) >> 16 & 1;
    }
    // the default material's render side, where it is needed
    const auto standard = [&] {
        const uint32_t proxy = material_lookup::proxy_of<M>(ctx, M::r32(M::r32(kEngine) + 0xE8), 0, 0, sp - 0xA0);
        return material_lookup::material<M>(ctx, proxy, sp - 0xA0);
    };
    uint32_t s = 0;
    if (holes) {
        M::w32(policy + 0x18, 1);
        s = shader<M>(ctx, material, keep ? kPixelKeep : kPixel, factory);
    } else if (pixel && !keep) {
        M::w32(policy + 0x18, 1);
        s = shader<M>(ctx, standard(), kPixelPlain, factory);
    } else M::w32(policy + 0x18, 0);
    M::w32(policy + 0x20, s);
    M::w32(policy + 0x1C, 0);
    // 001829CC: does the material move its vertices?
    const bool moves = holes || (M::r32(material + 0x94) >> 27 & 1) || M::r8(owner + 0x3CE);
    s = shader<M>(ctx, moves ? material : standard(), kVertex, factory);
    M::w32(policy + 0x1C, s);
    ctx->gpr[1] = sp;
}
template void d3_MakeDepthPolicy<MemDirect>(ppu_context*);
template void d3_MakeDepthPolicy<MemOverlay>(ppu_context*);
