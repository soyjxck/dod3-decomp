/*
 * A skinned mesh's vertex shader values: 00FC5F20 (the bones, once a mesh) and 00FC62D0 (the matrices, for each element).
 *
 * The shader's parameters:  +04 local to world, +08 world to local, +0C the bones, +14 +18 two vectors of the mesh.
 * The vertex factory:  +240 the bones (pointer, number, 48 bytes each), +244 +250 the vectors, +25C +260 where the bones
 * of two earlier frames are, +264 +268 those frames.
 * The view:  +58 its frame, +250 what is added to a place, +524 bit 29 are there bones of the frame before.
 */
#pragma once
#include "d3/vec3_exact.h"
#include "d3/vertex_params.h"

namespace skin_vertex {
template <class M> inline float msub(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, -(double)b); }

template <class M> inline void element(ppu_context* ctx, uint32_t self, uint32_t shader_obj, uint32_t mesh, uint32_t index, uint32_t view)
{
    enum : uint32_t { kConst = 0x00FC62C0 };            /* in the code: 1, -1, 0 */
    const uint64_t frame = ctx->gpr[1] - 0x130;
    const uint32_t f = (uint32_t)frame;
    const uint32_t list = M::r32(mesh + 0xB0), factory = M::r32(mesh + 0xF0);
    const uint32_t e = (list ? list : mesh) + index * 176;
    const uint32_t shader = M::r32(shader_obj + 0x2C);

    if (vparam::bytes_of<M>(self + 4)) {
        M::move(f + 0x70, e, 48);
        d3_wf<M>(f + 0xA0, d3_rf<M>(e + 0x30) + d3_rf<M>(view + 0x250));
        d3_wf<M>(f + 0xA4, d3_rf<M>(e + 0x34) + d3_rf<M>(view + 0x254));
        d3_wf<M>(f + 0xA8, d3_rf<M>(e + 0x38) + d3_rf<M>(view + 0x258));
        M::w32(f + 0xAC, M::r32(e + 0x3C));
        vparam::set<M>(ctx, frame, shader, self + 4, 64, f + 0x70);
    }
    if (vparam::bytes_of<M>(self + 8)) {
        const d3v::V3 x = d3v::rd3<M>(e), y = d3v::rd3<M>(e + 0x10), z = d3v::rd3<M>(e + 0x20);
        const float a = msub<M>(x.y, z.z, x.z * z.y);
        const float b = msub<M>(y.y, z.z, y.z * z.y);
        const float c = msub<M>(x.y, y.z, x.z * y.y);
        const float d = d3v::fma1(z.x, c, msub<M>(x.x, b, y.x * a));    /* the determinant: below 0 it mirrors */
        for (uint32_t i = 0; i < 64; i += 16) M::move(f + 0xB0 + i, (e + 0x40 + i) & ~15u, 16);
        const uint32_t before = M::r32(view + 0x58) - 1;
        uint32_t where = 0xFFFFFFFFu;
        if (M::r32(factory + 0x264) == before) where = M::r32(factory + 0x25C);
        else if (M::r32(factory + 0x268) == before) where = M::r32(factory + 0x260);
        const bool moved = where != 0xFFFFFFFFu && (M::r32(view + 0x524) >> 29 & 1);
        const uint32_t one = M::r32(kConst), zero = M::r32(kConst + 8);
        M::w32(f + 0xBC, d >= 0.0f ? one : M::r32(kConst + 4));
        M::w32(f + 0xCC, moved ? one : zero);
        M::w32(f + 0xDC, zero);
        M::w32(f + 0xEC, zero);
        vparam::set<M>(ctx, frame, shader, self + 8, 64, f + 0xB0);
    }
}

enum : uint32_t { kOldBones = 0x01A24810 + 0xA8 };      /* set: the bones of earlier frames are kept (never, it seems) */

/* False: they are, and nothing is done yet. */
template <class M> inline bool bones(ppu_context* ctx, uint32_t self, uint32_t shader_obj, uint32_t factory)
{
    if (M::r32(kOldBones)) return false;
    const uint64_t frame = ctx->gpr[1] - 0xE0;
    const uint32_t shader = M::r32(shader_obj + 0x2C);
    const uint32_t list = M::r32(factory + 0x240);
    int32_t size = (int32_t)(M::r32(list + 4) * 48);
    const int32_t bytes = M::r16(self + 0xE);
    if (size > bytes) size = bytes;
    if (size > 0) vparam::put<M>(ctx, frame, shader, M::r16(self + 0xC), (uint32_t)size, M::r32(list));
    vparam::set<M>(ctx, frame, shader, self + 0x14, 12, factory + 580);
    vparam::set<M>(ctx, frame, shader, self + 0x18, 12, factory + 592);
    return true;
}
}  // namespace skin_vertex
