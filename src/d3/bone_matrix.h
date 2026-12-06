// A bone of a skeletal mesh component: its place in the world as a matrix (004CAB78).
//
// USkeletalMeshComponent: 0x90 LocalToWorld (four rows), 0x250/0x254 the bones in the space of the component (FBoneAtom,
// 32 bytes: x y z w, then translation and scale), 0x29C the component whose bones it uses instead (or 0), 0x2A0/0x2A4
// which of them.
#pragma once
#include "d3/v4.h"

namespace d3bone {

// The place of the bone's atom, or 0 (then the matrix is the identity).
template <class M> inline uint32_t atom_at(uint32_t component, uint32_t bone)
{
    if (const uint32_t parent = M::r32(component + 0x29C)) {
        if (bone >= M::r32(component + 0x2A4)) return 0;
        const uint32_t b = M::r32(M::r32(component + 0x2A0) + (bone << 2));
        if (b == 0xFFFFFFFFu || (int32_t)b >= (int32_t)M::r32(parent + 0x254)) return 0;
        return M::r32(parent + 0x250) + (b << 5);
    }
    const uint32_t n = M::r32(component + 0x254);
    if (!n || bone >= n) return 0;
    return M::r32(component + 0x250) + (bone << 5);
}

// The constants of the code: -0 in each lane, the mask of lane 3, four ones. They never change, but made calls do.
struct K {
    V4 nz, one;
    V4u w;
    template <class M> static K get()
    {
        K k;
        k.nz = v4_ld<M>(0x01A57100);
        k.w = (V4u)v4_ld<M>(0x01A57110);
        k.one = v4_ld<M>(0x015FBED0);
        return k;
    }
};

// FBoneAtom::ToMatrix: the four rows.
inline void atom_rows(const K& k, V4 q, V4 t, V4 (&row)[4])
{
    const V4 s = V4_SPLAT(t, 3), q2 = v4_madd(s, q + q, k.nz), sq = v4_madd(q, q2, k.nz);
    const V4 a = v4_madd(V4_SHUF(q, q, 0, 1, 0, 0), V4_SHUF(q2, q2, 1, 2, 2, 0), k.nz);    // xy yz xz
    const V4 b = v4_madd(V4_SHUF(q2, q2, 2, 0, 1, 0), V4_SPLAT(q, 3), k.nz);               // zw xw yw
    const V4 d = v4_andc(s - (V4_SHUF(sq, sq, 1, 0, 0, 0) + V4_SHUF(sq, sq, 2, 2, 1, 0)), k.w);
    const V4 p = a + b, m = a - b;
    const V4 u = V4_SHUF(p, m, 0, 1, 4, 6);                                                // xy+zw yz+xw xy-zw xz-yw
    const V4 v = V4_SHUF(p, m, 2, 5, 0, 0);                                                // xz+yw yz-xw
    row[0] = V4_SHUF(d, u, 0, 4, 7, 3);
    row[1] = V4_SHUF(u, d, 2, 5, 1, 7);
    row[2] = V4_SHUF(v, d, 0, 1, 6, 7);
    row[3] = v4_sel(t, k.one, k.w);
}

// 004CAB78
template <class M> inline void bone_matrix(uint32_t out, uint32_t component, uint32_t bone)
{
    const uint32_t atom = atom_at<M>(component, bone);
    if (__builtin_expect(!atom, 0)) {
        for (uint32_t i = 0; i < 64; i += 16) v4_st<M>(out + i, v4_ld<M>(0x01A0C4C0 + i));
        return;
    }
    V4 row[4];
    const K k = K::get<M>();
    atom_rows(k, v4_ld<M>(atom), v4_ld<M>(atom + 16), row);
    const V4 l0 = v4_ld<M>(component + 0x90), l1 = v4_ld<M>(component + 0xA0), l2 = v4_ld<M>(component + 0xB0), l3 = v4_ld<M>(component + 0xC0);
    V4b o[4];
    for (int i = 0; i < 4; i++) {
        V4 r = v4_madd(V4_SPLAT(row[i], 0), l0, k.nz);
        r = v4_madd(V4_SPLAT(row[i], 1), l1, r);
        r = v4_madd(V4_SPLAT(row[i], 2), l2, r);
        r = v4_madd(V4_SPLAT(row[i], 3), l3, r);
        o[i] = v4_swap((V4b)v4_fix(r));
    }
    M::wr(out & ~3u, o, 64);
}

}  // namespace d3bone
