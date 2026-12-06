// The game's pawns (ASqex03GamePawn): fields, virtual slots, small getters, and the parts a pawn is made of.
// A part (32 bytes, at pawn + 0x7C0, count + 0x7C4): height half 0, radius 4, z offset 8, bone 0xC, offset 0x10.
//
// A virtual call: the slot's descriptor says which function it is. The ones known here are written out; the others go
// through the pointer. Functions that the port replaces (0095B0CC, 009533C4, 00954200, 00986C40, 00959B28, 0095BA40,
// 00955740) must always go through the pointer.
#pragma once
#include "cpu/decomp.h"
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace d3pawn {

enum : uint32_t {
    kGWorld = 0x0199B880,
    kSkelMeshClass = 0x0199B05C,      // USkeletalMeshComponent's class
    kGamePawnClass = 0x019A72B8,      // ASqex03GamePawn's
    kInstallationClass = 0x019A7880,  // ASqex03GameInstallation's
    kSin = 0x019AD65C,                // GMath's sine table, 16384 floats
    kZeroF = 0x0008B6F0,
};

template <class M> inline uint32_t slot(uint32_t obj, uint32_t s) { return M::r32(M::r32(obj) + s); }
template <class M> inline void vcall(ppu_context* ctx, uint32_t desc) { d3_icall<M>(ctx, M::r32(desc)); }

// Object's class or one of its supers.
template <class M> inline bool is_a(uint32_t obj, uint32_t cls)
{
    if (!cls) return true;
    uint32_t c = M::r32(obj + 0x34);
    while (c && c != cls) c = M::r32(c + 0x40);
    return c != 0;
}

// GWorld's level's AWorldInfo.
template <class M> inline uint32_t world_info() { return M::r32(M::r32(M::r32(M::r32(kGWorld) + 0x50) + 0x3C)); }

// the player's characters and the like: states 1, 2, 3 and 6
inline bool player_mode(uint32_t m) { return m < 8 && (0x4E >> m & 1); }
inline bool high_mode(uint32_t m) { return m - 11u < 5u; }      // 11 to 15

// 0093003C: the entry of the pawn's table for its kind (168 bytes each)
template <class M> inline uint32_t kind_entry(uint32_t p)
{
    const uint32_t cfg = M::r32(p + 0x5EC);
    if (!cfg) return 0;
    const uint32_t i = M::r8(p + 0x102F);
    if ((int32_t)i >= (int32_t)M::r32(p + 0x6EC)) return 0;
    const uint32_t t = M::r32(M::r32(p + 0x6E8) + i * 4);
    if (!t) return 0;
    uint32_t tab = t;
    if (M::r8(p + 0x102D)) {
        const uint32_t o = M::r32(M::r32(p + 0x6F4));
        if (o) tab = o;
    }
    return M::r32(tab + 0x134) + M::r32(cfg + 0x118) * 168;
}

// The place of a bone in the world: the translation of 004CAB78's matrix.
template <class M> inline V4 bone_place(uint32_t mesh, uint32_t bone)
{
    uint32_t atom = 0;
    const uint32_t parent = M::r32(mesh + 0x29C);
    if (parent) {
        if (bone < M::r32(mesh + 0x2A4)) {
            const uint32_t b = M::r32(M::r32(mesh + 0x2A0) + bone * 4);
            if (b != 0xFFFFFFFFu && (int32_t)b < (int32_t)M::r32(parent + 0x254)) atom = M::r32(parent + 0x250) + b * 32;
            else return v4_ld<M>(0x01A0C4F0);
        } else return v4_ld<M>(0x01A0C4F0);
    } else {
        const uint32_t n = M::r32(mesh + 0x254);
        if (n == 0 || bone >= n) return v4_ld<M>(0x01A0C4F0);      // the matrix without a bone
        atom = M::r32(mesh + 0x250) + bone * 32;
    }
    const V4 zero = v4_ld<M>(0x01A57100);
    const V4 t = v4_sel(v4_ld<M>(atom + 16), v4_ld<M>(0x015FBED0), (V4u)v4_ld<M>(0x01A57110));
    V4 r = v4_madd(V4_SPLAT(t, 0), v4_ld<M>(mesh + 0x90), zero);
    r = v4_madd(V4_SPLAT(t, 1), v4_ld<M>(mesh + 0xA0), r);
    r = v4_madd(V4_SPLAT(t, 2), v4_ld<M>(mesh + 0xB0), r);
    return v4_fix(v4_madd(V4_SPLAT(t, 3), v4_ld<M>(mesh + 0xC0), r));
}

// 009545D8: the place of a pawn's part.
template <class M> inline d3v::V3 part_place(uint32_t p, uint32_t k)
{
    using d3v::fma1;
    const uint32_t part = M::r32(p + 0x7C0) + k * 32;
    const uint32_t bone = M::r32(part + 0xC);
    if (bone == 0xFFFFFFFFu) return { d3_rf<M>(p + 0x54), d3_rf<M>(p + 0x58), d3_rf<M>(p + 0x5C) };
    const V4 at = bone_place<M>(M::r32(p + 0x384), bone);
    d3v::V3 r = { at[0], at[1], at[2] };
    const float zero = d3_rf<M>(kZeroF), ox = d3_rf<M>(part + 0x10), oy = d3_rf<M>(part + 0x14), oz = d3_rf<M>(part + 0x18);
    if (ox == zero && oy == zero && oz == zero) return r;
    const uint32_t pitch = M::r32(p + 0x60), yaw = M::r32(p + 0x64), roll = M::r32(p + 0x68);
    const auto sine = [](uint32_t a) { return d3_rf<M>(kSin + (a & 0xFFFC)); };
    const float sr = sine(roll), cp = sine(pitch + 16384), sp = sine(pitch), cr = sine(roll + 16384), sy = sine(yaw), cy = sine(yaw + 16384);
    const float spsr = sp * sr, crsp = cr * sp;
    const float bx = d3_rf<M>(0x01A0C494), by = d3_rf<M>(0x01A0C498), bz = d3_rf<M>(0x01A0C49C);
    const float x0 = fma1(ox, cp * cy, bx), y0 = fma1(ox, cp * sy, by), z0 = fma1(ox, sp, -(cp * sr * oy));
    const float zx = -fma1(crsp, cy, sr * sy), zy = fma1(cy, sr, -(crsp * sy));
    const float x1 = fma1(oz, zx, x0), y1 = fma1(oz, zy, y0), z1 = fma1(oz, cp * cr, z0);
    r.x += fma1(oy, fma1(spsr, cy, -(cr * sy)), x1);
    r.y += fma1(oy, fma1(spsr, sy, cr * cy), y1);
    r.z += z1 + bz;
    return r;
}

// Is it in the array of pawns at + 0x2A04? (a pointer never gives the index -1)
template <class M> inline bool in_list(uint32_t p, uint32_t q)
{
    const int32_t n = (int32_t)M::r32(p + 0x2A08);
    if (n <= 0) return false;
    const uint32_t a = M::r32(p + 0x2A04), end = a + ((uint32_t)n << 2);
    for (uint32_t i = a; i < end; i += 4)
        if (M::r32(i) == q) return true;
    return false;
}

}  // namespace d3pawn
