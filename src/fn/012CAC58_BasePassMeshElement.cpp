// D3FN 012CAC58 BasePassMeshElement ret=r3 unused=f1,v2 depth=3
// unused=f1,v2: f1 is what the last draw callee left; the only slot-0x1C sites that read f1 (3 of 2,038) call float getters of
// other hierarchies (00691FB0, 006BB440, 00CAD4A8). v2: of 2,038 slot-0x1C sites 2,029 overwrite it; the other 9 hand it on (to an indirect
// call or their caller) and all sit in physics code (006791D4/E0, 0080D278, 00813020, 00814008) calling slot 0x1C of its own
// classes, not a drawing policy's.
// The base pass's virtual function for a mesh that a scene proxy draws: (self, mesh), as 012CC104 is the depth pass's. A
// see-through material, blend mode 6, and those that distort (material's slot 0x48) are left out. self: +8 view, +C depth group,
// +14 scene info, +18 -, +1BC bits (31: no fog, 27: never twice, 30: something was drawn).
#include "d3/moving_mesh.h"

D3_LIFTED_DECL(012CAC58);

template <class M> void d3_BasePassMeshElement(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], mesh = (uint32_t)ctx->gpr[4];
    if ((M::r32(mesh + 0xD8) >> 18 & 7) != M::r32(self + 0xC)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xF0;
    const uint32_t f = (uint32_t)frame;
    const uint32_t material = material_lookup::material<M>(ctx, M::r32(mesh + 0xF4), frame);
    if (M::r32(material) != mesh_policy::kMaterialVtable) {
        ctx->gpr[3] = self;
        ctx->gpr[4] = mesh;
        return D3_LIFTED(M, ctx, 012CAC58);
    }
    const uint32_t owner = M::r32(material + mesh_policy::kOwner), lighting = M::r8(owner + 0x3CD), bits = M::r32(owner + 0x624);
    const bool twice = (bits >> 28 & 1) && lighting != 1 && lighting != 2 && !(M::r32(self + 0x1BC) >> 27 & 1) && (bits >> 27 & 1) &&
                       mesh_policy::translucent(M::r8(owner + 0x3CC));
    const uint32_t blend = M::r32(material + 0xA0) ? M::r32(material + 0x9C) : M::r8(owner + 0x3CC);
    const bool drawn = !mesh_policy::translucent(blend) && blend != 6 && (!(M::r32(owner + 0x628) >> 17 & 1) || (bits >> 20 & 1));
    ctx->gpr[1] = frame;
    for (int back = twice; back >= 0; back--) {
        if (drawn) {
            M::w32(f + 0x80, mesh);
            M::w32(f + 0x84, material);
            M::w32(f + 0x88, M::r32(self + 0x14));
            M::w32(f + 0x8C, blend);
            M::w32(f + 0x90, lighting);
            M::w32(f + 0x94, !(M::r32(self + 0x1BC) >> 31));
            M::w32(f + 0x70, M::r32(self + 8));
            M::w32(f + 0x74, (uint32_t)back);
            M::w32(f + 0x7C, M::r32(self + 0x18));
            if (!moving_mesh::lit<M>(ctx, f + 0x80, f + 0x70)) {
                ctx->gpr[1] = frame;
                ctx->gpr[3] = frame + 0x80;
                ctx->gpr[4] = frame + 0x70;
                D3_CALL(M, ctx, 0128B440);
            }
        }
        M::w32(self + 0x1BC, M::r32(self + 0x1BC) | (uint32_t)drawn << 30);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = drawn ? (uint64_t)twice + 1 : 0;
}
template void d3_BasePassMeshElement<MemDirect>(ppu_context*);
template void d3_BasePassMeshElement<MemOverlay>(ppu_context*);
