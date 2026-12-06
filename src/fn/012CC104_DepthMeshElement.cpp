// D3FN 012CC104 DepthMeshElement ret=r3 depth=6 state=wip
// The depth pass's virtual function for a mesh that a scene proxy draws: (self, mesh). Meshes of another depth group are left
// out; a two-sided material lit on both sides is drawn twice, back faces first. self: +8 view, +C depth group, +10 +14 what is
// wanted, +18 scene info, +1BC bits (27: never twice, 30: something was drawn).
#include "d3/depth_pass.h"

D3_LIFTED_DECL(012CC104);

template <class M> void d3_DepthMeshElement(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], mesh = (uint32_t)ctx->gpr[4];
    if ((M::r32(mesh + 0xD8) >> 18 & 7) != M::r32(self + 0xC)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xA0;
    const uint32_t material = material_lookup::material<M>(ctx, M::r32(mesh + 0xF4), frame);
    if (M::r32(material) != mesh_policy::kMaterialVtable) {
        ctx->gpr[3] = self;
        ctx->gpr[4] = mesh;
        return D3_LIFTED(M, ctx, 012CC104);
    }
    const uint32_t owner = M::r32(material + mesh_policy::kOwner), lighting = M::r8(owner + 0x3CD), bits = M::r32(owner + 0x624);
    const bool twice = (bits >> 28 & 1) && lighting != 1 && lighting != 2 && !(M::r32(self + 0x1BC) >> 27 & 1) && (bits >> 27 & 1) &&
                       mesh_policy::translucent(M::r8(owner + 0x3CC));
    uint32_t sum = 0;
    for (int back = twice; back >= 0; back--) {
        ctx->gpr[1] = frame;
        const uint32_t view = M::r32(self + 8), wanted = M::r32(self + 0x10), keep = M::r32(self + 0x14), info = M::r32(self + 0x18);
        int drawn = depth_pass::draw<M>(ctx, view, (int32_t)wanted, keep, mesh, (uint64_t)back, info);
        if (drawn < 0) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = view;
            ctx->gpr[4] = (uint64_t)wanted << 32 | keep;
            ctx->gpr[5] = mesh;
            ctx->gpr[6] = (uint64_t)back;
            ctx->gpr[7] = M::r32(self + 0x1BC) >> 31;
            ctx->gpr[8] = info;
            ctx->gpr[9] = (uint64_t)(int64_t)(int32_t)M::r32(self + 0x1C);
            D3_CALL(M, ctx, 006B08A8);
            drawn = (int)ctx->gpr[3];
        }
        sum += (uint32_t)drawn;
        M::w32(self + 0x1BC, M::r32(self + 0x1BC) | ((uint32_t)drawn & 1) << 30);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)sum;
}
template void d3_DepthMeshElement<MemDirect>(ppu_context*);
template void d3_DepthMeshElement<MemOverlay>(ppu_context*);
