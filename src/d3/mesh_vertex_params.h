/*
 * 01216C28, a material's vertex shader values for one element of a mesh: (parameters, where the shader's address is, the
 * primitive's scene proxy or 0, the mesh, which element, the view). Nearly every shader has only the two matrices.
 *
 * Parameters:  +00 local to world, +04 its inverse, +1C (two floats of the view, the sign of something), +20 the bounds' sphere,
 *              +24 a vector of the light environment, +28 the element's x axis, +2C +30 +34 rare (left to the original).
 */
#pragma once
#include "d3/material_lookup.h"
#include "d3/vec3_exact.h"
#include "d3/vertex_params.h"

namespace mesh_vertex {
/* the element's matrices: 176 bytes each, at mesh + B0's pointer or in the mesh itself */
template <class M> inline uint32_t element(uint32_t mesh, uint32_t index)
{
    const uint32_t list = M::r32(mesh + 0xB0);
    return (list ? list : mesh) + index * 176;
}

/* Is the primitive to be drawn as if seen from the far side? (a plane of the view, its bounds and its material) */
template <class M> inline bool behind(ppu_context* ctx, uint64_t frame, uint32_t prim, uint32_t mesh, uint32_t view)
{
    if (!M::r32(view + 0x508)) return false;
    float d = d3_rf<M>(prim + 0x40) * d3_rf<M>(view + 0x288);
    d = d3v::fma1(d3_rf<M>(prim + 0x3C), d3_rf<M>(view + 0x278), d);
    d = d3v::fma1(d3_rf<M>(prim + 0x44), d3_rf<M>(view + 0x298), d);
    d = d + d3_rf<M>(view + 0x2A8) - d3_rf<M>(prim + 0x54);
    if (d <= d3_rf<M>(view + 0x264)) return false;
    if (M::r32(prim + 0x34) >> 14 & 1) return false;
    const uint32_t proxy = M::r32(mesh + 0xF4);
    if (!proxy) return true;
    const uint32_t material = material_lookup::material<M>(ctx, proxy, frame);
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = frame;
    ctx->gpr[3] = material;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(material) + 0xEC)));
    const uint32_t mode = (uint32_t)ctx->gpr[3];      /* 0016CDC4 inlined: 0 for blend modes 0, 1, 6 and 8, else 1 */
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[3] = (mode == 0 || mode == 1 || mode == 6 || mode == 8) ? 0 : 1;
    ctx->gpr[1] = r1;
    return !(uint32_t)ctx->gpr[3];
}

/* False: one of the rare parameters; nothing is done yet. */
template <class M> inline bool set(ppu_context* ctx, uint32_t self, uint32_t shader_at, uint32_t prim, uint32_t mesh, uint32_t index, uint32_t view)
{
    enum : uint32_t { kConst = 0x003A9A80 };            /* in the code: 0, 1, 1e-8, 0.5 */
    const uint64_t frame = ctx->gpr[1] - 0x130;
    const uint32_t f = (uint32_t)frame;
    const uint32_t shader = M::r32(shader_at);
    if (prim) {
        if (M::r16(self + 0x2E) || M::r16(self + 0x32) || M::r16(self + 0x36)) return false;
        const uint32_t e = element<M>(mesh, index);
        if (vparam::bytes_of<M>(self + 0x24)) {
            if (const uint32_t light = M::r32(prim + 0xC)) {
                vparam::set<M>(ctx, frame, shader, self + 0x24, 12, light + 0x54);
            } else {
                M::fill(f + 0xC8, 0, 12);
                vparam::set<M>(ctx, frame, shader, self + 0x24, 12, f + 0xC8);
            }
        }
        if (vparam::bytes_of<M>(self + 0x20)) {
            M::move(f + 0x80, prim + 0x3C, 12);
            M::w32(f + 0x8C, M::r32(prim + 0x54));
            vparam::set<M>(ctx, frame, shader, self + 0x20, 16, f + 0x80);
        }
        if (vparam::bytes_of<M>(self + 0x1C)) {
            const bool b = behind<M>(ctx, frame, prim, mesh, view);
            M::move(f + 0xD4, view + 0x25C, 8);
            M::w32(f + 0xDC, M::r32(kConst + (b ? 4 : 0)));
            vparam::set<M>(ctx, frame, shader, self + 0x1C, 12, f + 0xD4);
        }
        if (vparam::bytes_of<M>(self + 0x28)) {
            d3v::V3 x = d3v::rd3<M>(e + 0x20);
            d3v::safe_normal(d3_rf<M>(kConst + 4), d3_rf<M>(kConst + 8), d3_rf<M>(kConst), d3_rf<M>(kConst + 12), x);
            d3_wf<M>(f + 0xB0, x.x);
            d3_wf<M>(f + 0xB4, x.y);
            d3_wf<M>(f + 0xB8, x.z);
            vparam::set<M>(ctx, frame, shader, self + 0x28, 12, f + 0xB0);
        }
    } else if (vparam::bytes_of<M>(self + 0x1C)) {
        M::fill(f + 0xEC, 0, 12);
        vparam::set<M>(ctx, frame, shader, self + 0x1C, 12, f + 0xEC);
    }
    const uint32_t e = element<M>(mesh, index);
    vparam::set<M>(ctx, frame, shader, self, 64, e);
    vparam::set<M>(ctx, frame, shader, self + 4, 64, e + 64);
    return true;
}
}  // namespace mesh_vertex
