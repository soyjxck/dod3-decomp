// The bodies of a physics asset and their bones, for the checks of a whole asset (00978C48, 00675D30).
//
// Component: 90 its matrix, 1E4 mesh (BC names to bones: elements, EC/F0/F4 heads), 250/254 atoms, 29C the component whose
// bones it uses, 2A0/2A4 which. Body: 48 its shapes (FKAggregateGeom), 84 the bone's name, 8C flags.
#pragma once
#include "d3/box_check.h"

namespace d3box {

template <class M> inline void fetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}

// What all bodies of one call share, read when the first one needs it.
struct Bones {
    bool mesh_read = false, bones_read = false;
    uint32_t elems, heads, mask, size;                  // names to bones (004C32C4)
    uint32_t parent, map, map_n, atoms, atom_n;
    V4 l[4], la[3];
    float det;
    d3bone::K k;

    // 004CB194: the bone of a name; -1 is none
    template <class M> int32_t find(uint32_t comp, uint32_t hi, uint32_t lo)
    {
        if (!(hi | lo)) return -1;
        if (!mesh_read) {
            mesh_read = true;
            size = 0;
            const uint32_t mesh = M::r32(comp + 0x1E4);
            if (mesh && (size = M::r32(mesh + 0xF4)) != 0) {
                elems = M::r32(mesh + 0xBC);
                heads = M::r32(mesh + 0xF0);
                if (!heads) heads = mesh + 0xEC;
                mask = size - 1;
            }
        }
        if (!size) return -1;
        const uint64_t key = (uint64_t)hi << 32 | lo;
        for (uint32_t i = M::r32(heads + ((hi & mask) << 2)); i != 0xFFFFFFFFu; ) {
            const uint32_t e = elems + i * 20;
            if (M::r64(e) == key) return e ? (int32_t)M::r32(e + 8) : -1;
            i = M::r32(e + 12);
        }
        return -1;
    }
    // where the atom of a bone is, or 0 (d3bone::atom_at with what does not change kept)
    template <class M> uint32_t atom(uint32_t comp, uint32_t bone)
    {
        if (!bones_read) {
            bones_read = true;
            parent = M::r32(comp + 0x29C);
            if (parent) {
                map_n = M::r32(comp + 0x2A4);
                if (map_n) {
                    map = M::r32(comp + 0x2A0);
                    atom_n = 0;
                }
            } else if ((atom_n = M::r32(comp + 0x254)) != 0) atoms = M::r32(comp + 0x250);
            k = d3bone::K::get<M>();
            for (int i = 0; i < 4; i++) l[i] = v4_ld<M>(comp + 0x90 + 16 * i);
            const V4 c0 = V4_SHUF(l[1], l[1], 1, 2, 0, 3), c1 = V4_SHUF(l[2], l[2], 2, 0, 1, 3), c2 = V4_SHUF(l[1], l[1], 2, 0, 1, 3), c3 = V4_SHUF(l[2], l[2], 1, 2, 0, 3);
            const V4 x = l[0] * (c0 * c1 - c2 * c3);
            det = __builtin_fabsf(x[0] + x[1] + x[2]);
            if (!finite3(l[0]) || !finite3(l[1]) || !finite3(l[2]) || !finite3(l[3])) det = 0.0f;
        }
        if (parent) {
            if (bone >= map_n) return 0;
            const uint32_t b = M::r32(map + (bone << 2));
            if (b == 0xFFFFFFFFu || (int32_t)b >= (int32_t)M::r32(parent + 0x254)) return 0;
            return M::r32(parent + 0x250) + (b << 5);
        }
        return bone < atom_n ? atoms + (bone << 5) : 0;
    }
    // the bone's matrix (004CAB78)
    template <class M> void matrix(uint32_t at, V4* m)
    {
        if (!at) {
            for (int i = 0; i < 4; i++) m[i] = v4_ld<M>(0x01A0C4C0 + 16 * i);
            return;
        }
        V4 row[4];
        d3bone::atom_rows(k, v4_ld<M>(at), v4_ld<M>(at + 16), row);
        for (int i = 0; i < 4; i++) m[i] = v4_fix(times(row[i], l, k.nz));
    }
};

// The matrix of a body's bone with its three directions made 1 long; false when it is flat (then the body is left out).
// The constants: 1.0, the least determinant (a double), the least square of a length and, after it, 0.5.
template <class M> inline bool unit_directions(V4* m, uint32_t one_ea, uint32_t det_ea, uint32_t tiny_ea)
{
    const V4 r0 = m[0], r1 = m[1], r2 = m[2];
    const float m00 = r0[0], m01 = r0[1], m02 = r0[2], m10 = r1[0], m11 = r1[1], m12 = r1[2], m20 = r2[0], m21 = r2[1], m22 = r2[2];
    const float a = fma1(m01, m22, -(m02 * m21)), c = fma1(m11, m22, -(m12 * m21)), e = fma1(m01, m12, -(m02 * m11));
    const double det = __builtin_fabsf(fma1(m20, e, fma1(m00, c, -(m10 * a))));
    const uint64_t lw = M::r64(det_ea);
    double least;
    memcpy(&least, &lw, 8);
    if (det <= least) return false;
    V4 x, y, z;
    turn3(m, x, y, z);
    const float one = d3_rf<M>(one_ea), tiny = d3_rf<M>(tiny_ea), half = d3_rf<M>(tiny_ea + 4);
    const V4 len = v4_madd2(z, z, v4_madd2(x, x, y * y)), inv = inverse_length(len, half, one);
    const V4 by = v4_sel(v4_splat(one), inv, (V4u)((len - v4_splat(tiny)) >= v4_splat(0.0f)));
    const V4 keep = { 1.0f, 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; i++) {
        V4 v = keep * by[i];
        v[3] = 1.0f;
        m[i] = m[i] * v;
    }
    return true;
}

}  // namespace d3box
