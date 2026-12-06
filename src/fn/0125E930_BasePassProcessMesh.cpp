// D3FN 0125E930 BasePassProcessMesh ret=none unused=r3,f1,v2 depth=2
// How the base pass draws a mesh: (the mesh { mesh, material, its scene info or 0, blend mode, kind of pass, fog? }, the
// draw). Nearly all meshes drawn this way have no light map and no light that needs a policy of its own, and go through
// 0121D5E8 to 012187E8. Those are told here, without a call: what the original asks of the material on the way are loads
// for the one known class. Everything else goes to the lifted body.
#include "d3/mesh_policy.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(0125E930);

template <class M> void d3_BasePassProcessMesh(ppu_context* ctx)
{
    const uint32_t x = (uint32_t)ctx->gpr[3], d = (uint32_t)ctx->gpr[4];
    const uint32_t material = M::r32(x + 4), info = M::r32(x + 8), kind = M::r32(x + 16);
    // no light map (or a kind of pass that takes none)
    bool usual = (kind == 2 || !M::r32(M::r32(x) + 0xE0)) && M::r32(material) == mesh_policy::kMaterialVtable;
    const bool lit = usual && kind != 2 && info && !(M::r32(M::r32(material + mesh_policy::kOwner) + 0x628) >> 31);
    if (lit) usual = !(M::r32(d + 16) && M::r32(d + 12)) && !M::r32(info + 0xB8);
    // 0121D5E8: a translucent mesh in fog, which may have fog of its own
    if (usual && M::r32(x + 20)) {
        const uint32_t mode = M::r32(x + 12);
        if (mesh_policy::translucent(mode) && mode != 4 && mode != 5 && info) usual = !M::r32(info + 0xCC);
    }
    if (!usual) return D3_LIFTED(M, ctx, 0125E930);
    const uint64_t r1 = ctx->gpr[1], frame = r1 - 0x480, inner = frame - 0xB0;
    ctx->gpr[1] = inner;
    ctx->gpr[3] = d;
    ctx->gpr[4] = x;
    ctx->gpr[5] = (uint32_t)frame + (lit ? 987 : 989);      // (two objects without fields)
    ctx->gpr[6] = (uint32_t)frame + (lit ? 988 : 990);
    ctx->gpr[7] = (uint32_t)inner + 128;
    D3_CALL(M, ctx, 012187E8);
    ctx->gpr[1] = r1;
}
template void d3_BasePassProcessMesh<MemDirect>(ppu_context*);
template void d3_BasePassProcessMesh<MemOverlay>(ppu_context*);
