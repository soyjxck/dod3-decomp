/*
 * The start of every mesh drawing policy, as 00605E5C makes it: what a mesh
 * is drawn with, and four bits about the rasterizer.
 *
 * The policy: +0 vtable, +4 vertex factory, +8 material proxy, +0xC material,
 * +0x10 bits (31 two-sided, 30 wireframe, 29 cull although two-sided, 28 the
 * argument `complexity`), +0x14 depth bias.
 *
 * The bits come from the material, which the guest asks through five virtual
 * functions. For a material of the class with the vtable 0163A2A8, the only
 * one recorded, they are read here: each of those functions is one load from
 * the UMaterial at +0xA8.
 */
#pragma once
#include "cpu/decomp.h"

namespace mesh_policy {
enum : uint32_t {
    kVtable = 0x016BFE20,
    kMaterialVtable = 0x0163A2A8,
    kOwner = 0xA8,
};

/* 0016CDC4: the blend mode */
inline bool translucent(uint32_t blend) { return blend > 1 && blend != 6 && blend != 8; }

/* 00605E5C's virtual calls on `material`. */
template <class M> inline uint32_t bits(uint32_t material, bool force, bool complexity, bool keep)
{
    const uint32_t owner = M::r32(material + kOwner);
    const uint32_t two_sided = M::r32(owner + 0x624) >> 28 & 1;
    uint32_t b = (two_sided | (uint32_t)force) << 31 | (M::r32(owner + 0x628) >> 21 & 1) << 30 | (uint32_t)complexity << 28;
    if (two_sided || force) {
        const uint32_t lighting = M::r8(owner + 0x3CD);
        if (lighting != 1 && lighting != 2 && (M::r32(owner + 0x624) >> 27 & 1) && translucent(M::r8(owner + 0x3CC)) && !keep) b |= 1u << 29;
    }
    return b;
}

/* False: a material of another class; nothing is written, 00605E5C has to be called. */
template <class M>
inline bool make(uint32_t policy, uint32_t factory, uint32_t proxy, uint32_t material, bool complexity, bool force, float bias, bool keep)
{
    if (M::r32(material) != kMaterialVtable) return false;
    const uint32_t b = bits<M>(material, force, complexity, keep);
    M::w32(policy, kVtable);
    M::w32(policy + 4, factory);
    M::w32(policy + 8, proxy);
    M::w32(policy + 0xC, material);
    M::w32(policy + 0x10, (M::r32(policy + 0x10) & 0x0FFFFFFF) | b);
    d3_wf<M>(policy + 0x14, bias);
    return true;
}
}  // namespace mesh_policy
