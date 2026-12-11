// D3FN 006A9F44 LightInteraction ret=f1 depth=1
// A static mesh's light interaction for one light (the render thread's, vtable 016BF1D8 slot 0): a light without
// static shadowing is uncached (5); else its light map holds the light (1), a vertex shadow map of the light's (2,
// with that map), a texture shadow map of the light's (3 or 4, with its texture and four floats), the light is in
// the mesh's irrelevant lights (0), or none of these (5). Lights are told apart by a 16-byte GUID: the light map's
// list by the one at light+0x18, the rest by the one at light+0x8. Six words into r3: the kind, then the rest.
// f1 is left as the original leaves it: the texture shadow map's float at 0x40 (kinds 3 and 4), else untouched.
#include "cpu/decomp.h"

namespace {
enum : uint32_t {
    kLightFlags = 0x144,    // bit 0x20000000: static shadowing
    kGuid = 0x08,           // the light's GUID, four words
    kMapGuid = 0x18,        // the GUID its light map knows it by
    kOwner = 0x18,          // self: the mesh
    kLod = 0x1C,            // self: the LOD
    kLods = 0x224,          // mesh: {data, count}, 44-byte elements
    kIrrelevant = 0x218,    // mesh: {data, count} of GUIDs
    kLodShadowTex = 0x00,   // LOD: {data, count} of texture shadow maps
    kLodShadowVtx = 0x0C,   // LOD: {data, count} of vertex shadow maps
    kLodLightMap = 0x18,    // LOD: the light map; its GUID list {data, count} at +4
};

// The first GUID in [from, from + 16 * n) equal to g; 0 when none.
template <class M> uint32_t find_guid(uint32_t from, uint32_t end, const uint32_t g[4])
{
    for (uint32_t at = from; at < end; at += 16)
        if (M::r32(at) == g[0] && M::r32(at + 4) == g[1] && M::r32(at + 8) == g[2] && M::r32(at + 12) == g[3])
            return at;
    return 0;
}

template <class M> void put(uint32_t out, uint32_t kind, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    M::w32(out, kind);
    M::w32(out + 4, a);
    M::w32(out + 8, b);
    M::w32(out + 12, c);
    M::w32(out + 16, d);
    M::w32(out + 20, e);
}
}  // namespace

template <class M> void d3_LightInteraction(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], self = (uint32_t)ctx->gpr[4], light = (uint32_t)ctx->gpr[5];
    if (!(M::r32(light + kLightFlags) & 0x20000000u)) {
        put<M>(out, 5, 0, 0, 0, 0, 0);
        return;
    }
    const uint32_t mesh = M::r32(self + kOwner);
    const int32_t lod = (int32_t)M::r32(self + kLod);
    if (lod < (int32_t)M::r32(mesh + kLods + 4)) {
        const uint32_t e = M::r32(mesh + kLods) + (uint32_t)lod * 44u;
        if (const uint32_t lm = M::r32(e + kLodLightMap)) {
            const uint32_t data = M::r32(lm + 4);
            const uint32_t end = data + (M::r32(lm + 8) << 4);
            const uint32_t g[4] = { M::r32(light + kMapGuid), M::r32(light + kMapGuid + 4), M::r32(light + kMapGuid + 8),
                                    M::r32(light + kMapGuid + 12) };
            if (find_guid<M>(data, end, g)) {
                put<M>(out, 1, 0, 0, 0, 0, 0);
                return;
            }
        }
        // The counts are read again each time round, and the light's GUID with each entry, as the original does.
        for (int32_t i = 0; i < (int32_t)M::r32(e + kLodShadowVtx + 4); i++) {
            const uint32_t sm = M::r32(M::r32(e + kLodShadowVtx) + 4u * (uint32_t)i);
            if (!sm) continue;
            if (M::r32(sm + 0x68) == M::r32(light + kGuid) && M::r32(sm + 0x6C) == M::r32(light + kGuid + 4) &&
                M::r32(sm + 0x70) == M::r32(light + kGuid + 8) && M::r32(sm + 0x74) == M::r32(light + kGuid + 12)) {
                put<M>(out, 2, sm + 0x3C, 0, 0, 0, 0);
                return;
            }
        }
        for (int32_t i = 0; i < (int32_t)M::r32(e + kLodShadowTex + 4); i++) {
            const uint32_t slot = M::r32(e + kLodShadowTex) + 4u * (uint32_t)i;
            const uint32_t sm = M::r32(slot);
            if (!sm || !M::r32(sm + 0x3C)) continue;
            if (M::r32(sm + 0x50) == M::r32(light + kGuid) && M::r32(sm + 0x54) == M::r32(light + kGuid + 4) &&
                M::r32(sm + 0x58) == M::r32(light + kGuid + 8) && M::r32(sm + 0x5C) == M::r32(light + kGuid + 12)) {
                const uint32_t kind = M::r32(sm + 0x60) ? 3 : 4;
                const uint32_t again = M::r32(slot);   // read again, and the rest from there
                const float f40 = d3_rf<M>(again + 0x40);
                put<M>(out, kind, M::r32(again + 0x3C), M::r32(again + 0x40), M::r32(again + 0x44), M::r32(again + 0x48),
                       M::r32(again + 0x4C));
                ctx->fpr[1] = f40;
                return;
            }
        }
    }
    const uint32_t data = M::r32(mesh + kIrrelevant);
    const uint32_t end = data + (M::r32(mesh + kIrrelevant + 4) << 4);
    const uint32_t g[4] = { M::r32(light + kGuid), M::r32(light + kGuid + 4), M::r32(light + kGuid + 8), M::r32(light + kGuid + 12) };
    if (find_guid<M>(data, end, g)) {
        put<M>(out, 0, 0, 0, 0, 0, 0);
        return;
    }
    put<M>(out, 5, 0, 0, 0, 0, 0);
}
template void d3_LightInteraction<MemDirect>(ppu_context*);
template void d3_LightInteraction<MemOverlay>(ppu_context*);
