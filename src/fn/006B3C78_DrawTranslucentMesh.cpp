// D3FN 006B3C78 DrawTranslucentMesh ret=r3 depth=2
// One mesh in the translucency pass: (what is drawn into, two pairs of pointers in r4 and r5, mesh, is it the back face, -,
// primitive or null, hit proxy). Returns 0 for an opaque material; else asks the material how it is lit, gathers the
// primitive's lights into nine vectors where it has that bit, and hands all of it to 0125E930, which draws.
//
// The material is asked through ten virtual calls; for the class with the vtable 0163A2A8 they are reads here.
// Left to the lifted body, before anything is written: distortion, no depth test, its own depth function, light by light.
#include "d3/gcm.h"             // D3_LIFTED
#include "d3/material_lookup.h"
#include "d3/mesh_policy.h"

D3_LIFTED_DECL(006B3C78);

namespace {
enum : uint32_t { kZero = 0x0008B6F0 };

// The last light of the primitive's list that is not black, of a kind above 1, and without the bit 24; or 0.
template <class M> inline uint32_t main_light(uint32_t list)
{
    uint32_t found = 0;
    const float zero = d3_rf<M>(kZero);
    for (; list; list = M::r32(list + 0x34)) {
        const uint32_t light = M::r32(list + 0xC);
        if (M::r32(light + 0x148)) continue;
        float most = d3_rf<M>(light + 0xC0);
        for (uint32_t i = 0xC4; i <= 0xCC; i += 4) {
            const float v = d3_rf<M>(light + i);
            most = most - v >= 0.0f ? most : v;
        }
        if (most <= zero) continue;
        if (M::r8(light + 0x158) <= 1) continue;
        if (M::r32(light + 0x144) >> 24 & 1) continue;
        found = light;
    }
    return found;
}
}  // namespace

template <class M> void d3_DrawTranslucentMesh(ppu_context* ctx)
{
    const uint32_t mesh = (uint32_t)ctx->gpr[6], prim = (uint32_t)ctx->gpr[9], target = (uint32_t)ctx->gpr[3];
    const uint32_t proxy = M::r32(mesh + 0xF4);
    const uint64_t sp = ctx->gpr[1];
    uint64_t arg[11];
    for (int i = 3; i < 11; i++) arg[i] = ctx->gpr[i];
    const uint32_t material = material_lookup::material<M>(ctx, proxy, sp - 0x200);
    const auto lifted = [&] {
        for (int i = 3; i < 11; i++) ctx->gpr[i] = arg[i];
        D3_LIFTED(M, ctx, 006B3C78);
    };
    if (M::r32(material) != mesh_policy::kMaterialVtable) return lifted();
    const uint32_t owner = M::r32(material + mesh_policy::kOwner);
    const uint32_t blend = M::r32(material + 0xA0) ? M::r32(material + 0x9C) : M::r8(owner + 0x3CC);
    if (blend <= 1 || blend == 8) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t lighting = M::r8(owner + 0x3CD), bits = M::r32(owner + 0x624);
    // 15: distortion, 26: no depth test, 20: the other depth function
    if ((bits >> 15 & 1) || (bits >> 26 & 1) || ((bits >> 20 & 1) && mesh_policy::translucent(M::r8(owner + 0x3CC)))) return lifted();
    const bool lit = lighting != 2 && (M::r32(M::r32(target) + 0x18) & 2);
    const bool gather = prim && lit && (M::r32(prim + 0x34) >> 20 & 1);
    if (prim && lit && !gather) return lifted();            // light by light, after the draw

    const uint64_t r1 = sp - 0x200;
    const uint32_t at = (uint32_t)r1, sh = at + 0x80;
    ctx->gpr[1] = r1;
    M::fill(sh, 0, 144);
    uint32_t sun = 0;
    if (gather) {
        const uint32_t list = M::r32(prim + 0x94);
        sun = M::r32(prim + 0xC4);
        if (!sun) sun = main_light<M>(list);
        for (uint32_t l = list; l; l = M::r32(l + 0x34)) {
            const uint32_t light = M::r32(l + 0xC);
            if (light == sun || !(M::r32(light + 0x144) >> 19 & 1)) continue;
            ctx->gpr[3] = light;
            ctx->gpr[4] = prim + 60u;
            ctx->gpr[5] = r1 + 0x80;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(light) + 8)));
        }
    }
    const uint32_t lo5 = (uint32_t)arg[5], hi5 = (uint32_t)(arg[5] >> 32), hi4 = (uint32_t)(arg[4] >> 32);
    M::w32(at + 0x110, mesh);
    M::w32(at + 0x114, material);
    M::w32(at + 0x118, prim);
    M::w32(at + 0x11C, blend);
    M::w32(at + 0x120, lighting);
    M::w32(at + 0x124, (uint32_t)arg[8] == 0);
    M::w32(at + 0x128, target);
    M::w32(at + 0x12C, M::r32(lo5));
    M::w32(at + 0x130, sun);
    M::w32(at + 0x134, sh);
    M::w32(at + 0x138, gather);
    M::w32(at + 0x13C, (uint32_t)arg[7]);
    M::w32(at + 0x140, !lit);
    M::w32(at + 0x144, M::r32(hi4));
    M::w32(at + 0x148, M::r32(hi5));
    M::w32(at + 0x14C, (uint32_t)arg[10]);
    ctx->gpr[3] = r1 + 0x110;
    ctx->gpr[4] = r1 + 0x128;
    D3_CALL(M, ctx, 0125E930);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 1;
}
template void d3_DrawTranslucentMesh<MemDirect>(ppu_context*);
template void d3_DrawTranslucentMesh<MemOverlay>(ppu_context*);
