/*
 * FSkeletalMeshSceneProxy: one section of a skeletal mesh handed to a drawing
 * interface (0055FC90), with the small functions it calls written in.
 *
 * The proxy: +10 its matrix (4 rows), +50 the determinant, +74 flags, +98 the
 * USkeletalMesh, +9C the FSkeletalMeshObject, +AC flags, +B4 TArray of
 * 24 bytes a LOD (+0 TArray of 16 bytes a section: the material, bit 0 of +4
 * casts a shadow, +8 the material's number; +C which section is which).
 * The mesh object: +4 24 bytes a LOD (+0 TArray of hidden materials), +40,
 * +50 232 bytes a LOD (vertex factories), +5C what the game thread set.
 *
 * The batch is built in the function's own frame, as the original has it: the
 * frame's 560 bytes below r1, the batch (FMeshBatch) at +70, its element's
 * matrices at +70 and +B0. Bytes the original leaves alone are left alone.
 */
#pragma once
#include "d3/matrix_inverse.h"

/* 005D0C84: the vertex factory of a chunk */
template <class M> static inline uint32_t d3_skel_vertex_factory(uint32_t object, uint32_t lod, uint32_t chunk)
{
    const uint32_t info = M::r32(object + 4) + lod * 24, lods = M::r32(object + 0x50) + lod * 232, at = chunk * 4;
    if ((int32_t)M::r32(M::r32(object + 0x5C) + 0x2C) > 0) {
        if (M::r32(info + 0x14) && (int32_t)chunk >= 0 && (int32_t)chunk < (int32_t)M::r32(lods + 0xB4)) return M::r32(M::r32(lods + 0xB0) + at);
        return M::r32(M::r32(lods + 0x68) + at);
    }
    if (M::r32(object + 0x40)) return M::r32(lods + 0xE0);
    if (M::r32(info + 0x14) && (int32_t)chunk >= 0 && (int32_t)chunk < (int32_t)M::r32(lods + 0x9C)) return M::r32(M::r32(lods + 0x98) + at);
    return M::r32(M::r32(lods + 0x50) + at);
}
/* is the section's material hidden? */
template <class M> static inline bool d3_skel_hidden(uint32_t object, uint32_t lod, uint32_t section_info)
{
    const uint32_t lods = M::r32(object + 4) + lod * 24;
    const int32_t material = (int32_t)M::r32(section_info + 8);
    return material >= 0 && material < (int32_t)M::r32(lods + 4) && M::r32(M::r32(lods) + (uint32_t)material * 4) != 0;
}

/* 0055FC90 after its test for a hidden section, for a section whose triangles are not sorted to the left and right (its
 * byte +C is not 5). sp is r1 at the function's entry. */
template <class M>
static inline void d3_skel_draw_section(ppu_context* ctx, uint32_t self, uint32_t pdi, uint32_t view, uint32_t group, uint32_t lod_model, uint64_t lod,
                                        uint32_t section, uint32_t chunk, uint32_t section_info, uint64_t sp)
{
    const uint32_t f = (uint32_t)sp - 0x230, batch = f + 0x70;
    ctx->gpr[1] = sp - 0x230;
    const uint32_t object = M::r32(self + 0x9C);

    const uint32_t which = M::r16(section + 2);
    uint32_t code = M::r32(M::r32(M::r32(object) + 0x28)), factory;
    if (code == 0x005D0C84) factory = d3_skel_vertex_factory<M>(object, (uint32_t)lod, which);
    else {
        ctx->gpr[3] = object;
        ctx->gpr[4] = lod;
        ctx->gpr[5] = which;
        d3_icall<M>(ctx, code);
        factory = (uint32_t)ctx->gpr[3];
    }
    const uint32_t first = M::r32(section + 4);
    const uint32_t object2 = M::r32(self + 0x9C);
    code = M::r32(M::r32(M::r32(object2) + 0x4C));
    uint32_t indices = 0;
    if (code != 0x000C4800) {                       /* 000C4800 returns 0 */
        ctx->gpr[3] = object2;
        ctx->gpr[4] = lod;
        d3_icall<M>(ctx, code);
        indices = (uint32_t)ctx->gpr[3];
    }
    uint32_t last = M::r32(lod_model + 0x40) - 1;
    if (indices) {
        const uint32_t mesh = M::r32(self + 0x98);
        if (M::r32(mesh + 0x274) >> 31 && !M::r32(mesh + 0x1D8)) last += M::r32(mesh + 0x27C);
        else if (!(M::r32(mesh + 0x280) >> 31) || M::r32(mesh + 0x1D8)) indices = 0;
    }
    if (!indices) indices = M::r32(lod_model + 0x38);

    const uint32_t material = M::r32(section_info);
    code = M::r32(M::r32(M::r32(material) + 0x174));
    const uint32_t selected = M::r32(self + 0x74) >> 24 & 1;
    uint32_t proxy;
    if (code == 0x00208C68) proxy = M::r32(material + 0x1F8 + (selected ? 8 : 0));
    else {
        ctx->gpr[3] = material;
        ctx->gpr[4] = 0;
        ctx->gpr[5] = selected;
        d3_icall<M>(ctx, code);
        proxy = (uint32_t)ctx->gpr[3];
    }

    /* the batch: what the original sets, in one go */
    M::w32(f + 0x120, 0);
    M::w32(f + 0x130, 1);
    M::w32(f + 0x134, 1);
    M::w32(f + 0x140, 0);
    M::w32(f + 0x144, 0);
    M::w32(f + 0x14C, 0);
    M::w32(f + 0x150, 0);
    M::w32(f + 0x154, 0);
    M::w32(f + 0x15C, 0);
    M::w32(f + 0x160, factory);
    M::w32(f + 0x164, proxy);
    M::w32(f + 0x168, 0);
    M::w8(f + 0x16C, 0xFF);
    M::w32(f + 0x170, 0);
    M::w32(batch + 0x80, indices);
    M::w32(batch + 0x84, first);
    M::w32(batch + 0x8C, 0);
    M::w32(batch + 0x94, last);
    M::w32(batch + 0x98, 0);
    M::w32(batch + 0x9C, 0);

    code = M::r32(M::r32(M::r32(self) + 0x78));
    if (code == 0x00561788) {
        const V4 m[4] = {v4_ld<M>(self + 16), v4_ld<M>(self + 32), v4_ld<M>(self + 48), v4_ld<M>(self + 64)};
        for (uint32_t i = 0; i < 4; i++) v4_st<M>(batch + i * 16, m[i]);
        V4 inv[4];
        d3_matrix_inverse(m, v4_ldsplat<M>(0x000F76A0), inv);
        d3_st_rows<M>(batch + 64, inv);
    } else {
        M::w32(batch + 0x88, 0);
        ctx->gpr[3] = self;
        ctx->gpr[4] = view;
        ctx->gpr[5] = batch;
        ctx->gpr[6] = batch + 64;
        d3_icall<M>(ctx, code);
    }
    M::w32(batch + 0x88, M::r32(section + 8));
    M::w32(batch + 0x90, M::r32(chunk));

    /* the flags: the lowest 12 bits keep what the frame held */
    uint32_t bits = (M::r32(f + 0x148) & 0xFFFu) | 0x00020000u | (M::r32(self + 0xAC) >> 1 & 0x08000000u) | (group << 18 & 0x001C0000u);
    if (!(d3_rf<M>(self + 0x50) >= d3_rf<M>(0x0008B6F0))) bits |= 0x40000000u;
    bits |= (M::r32(section_info + 4) & 1) << 28;
    M::w32(f + 0x148, bits);

    ctx->gpr[3] = pdi;
    ctx->gpr[4] = batch;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(pdi) + 0x1C)));
    const uint32_t more = M::r32(f + 0x120);
    if (more) {
        M::w32(f + 0x130, 0);
        M::w32(f + 0x134, 0);
        ctx->gpr[3] = more;
        D3_CALL(M, ctx, 00010230);
    }
    ctx->gpr[1] = sp;
}
