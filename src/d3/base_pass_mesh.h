/*
 * 012187E8, the base pass's draw of one mesh without light maps: makes the drawing policy on the stack, sets what is
 * shared (base_pass.h), then each element's values, and draws it.
 *
 *   (draw's context { view, .. +14 back face, +18 +1C +20 three switches }, mesh and material { mesh, material, primitive's
 *   light or 0, blend mode, what kind of pass, fog? }, ...)
 *
 * The mesh:  +B0 elements (176 bytes each; none: the mesh itself), +C0 their number, +D8 flags, +F0 vertex factory, +F4 proxy.
 * The frame is kept as in the guest: policy at +AC, bound shaders at +74.
 */
#pragma once
#include "d3/base_pass.h"
#include "d3/mesh_shader.h"
#include "d3/mesh_vertex_params.h"

namespace base_pass {
enum : uint32_t {
    kColourBlack = 0x01A0C2F8,  /* 0, 0, 0, 1 */
    kNear = 0x012187E0,         /* in the code: the least difference, the policy's depth bias */
    kVertexType = 0x01AE3910, kPixelTypeColour = 0x01AE3D00, kPixelType = 0x01AE3C58,
};

/* Are the light's two colours anything but black? */
template <class M> inline bool coloured(uint32_t light)
{
    const float least = d3_rf<M>(kNear);
    for (uint32_t i = 0; i < 8; i++) {
        const float d = __builtin_fabsf(d3_rf<M>(light + 0x98 + 4 * i) - d3_rf<M>(kColourBlack + 4 * (i & 3)));
        if (i < 7 ? d >= least : !(d < least)) return true;
    }
    return false;
}
template <class M> inline uint32_t shader(ppu_context* ctx, uint64_t frame, uint32_t material, uint32_t type, uint32_t factory_type)
{
    if (const uint32_t s = mesh_shader::find<M>(material, type, factory_type)) return s;
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = frame;
    ctx->gpr[3] = material;
    ctx->gpr[4] = type;
    ctx->gpr[5] = factory_type;
    D3_CALL(M, ctx, 0016CDF4);
    ctx->gpr[1] = r1;
    return (uint32_t)ctx->gpr[3];
}
/* A shader's vertex factory parameters for an element: their virtual slot 0x14 (parameters, shader, mesh, element, view). */
template <class M> inline void factory_mesh(ppu_context* ctx, uint32_t shader_obj, uint32_t mesh, uint32_t index, uint32_t view)
{
    const uint32_t p = M::r32(shader_obj + 0x64);
    if (!p) return;
    const uint32_t vt = M::r32(p);
    if (vt == 0x016563C4) return skin_vertex::element<M>(ctx, p, shader_obj, mesh, index, view);
    ctx->gpr[3] = p;
    ctx->gpr[4] = shader_obj;
    ctx->gpr[5] = mesh;
    ctx->gpr[6] = index;
    ctx->gpr[7] = view;
    if (vt == 0x0165A1E0) D3_CALL(M, ctx, 00251938);
    else d3_icall<M>(ctx, M::r32(M::r32(vt + 0x14)));
}
template <class M> inline void hold(uint32_t object) { if (object) M::w32(object + 4, M::r32(object + 4) + 1); }
template <class M> inline void let_go(ppu_context* ctx, uint32_t object)
{
    if (!object) return;
    const uint32_t refs = M::r32(object + 4) - 1;
    M::w32(object + 4, refs);
    if (refs) return;
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(object) + 4)));
}

template <class M> inline void draw_mesh(ppu_context* ctx, uint32_t d, uint32_t x)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x190;
    const uint32_t f = (uint32_t)frame, policy = f + 0xAC;
    ctx->gpr[1] = frame;
    uint32_t mesh = M::r32(x);
    const uint32_t material = M::r32(x + 4), light = M::r32(x + 8), mode = M::r32(x + 0xC);
    const uint32_t factory = M::r32(mesh + 0xF0), proxy = M::r32(mesh + 0xF4);
    const bool fog = M::r32(x + 0x14) && (M::r32(mesh + 0xD8) >> 18 & 7) <= 1;
    const bool colours = light && M::r32(x + 0x10) != 2 && coloured<M>(light);
    const uint32_t bits = (uint32_t)colours << 31 | (M::r32(d + 0x18) & 1) << 30 | (M::r32(d + 0x1C) & 1) << 29 | (M::r32(d + 0x20) & 1) << 28 |
                          (M::r32(M::r32(M::r32(d)) + 0x48) & 1) << 27 | (uint32_t)fog << 26;
    if (!mesh_policy::make<M>(policy, factory, proxy, material, false, false, d3_rf<M>(kNear + 4), false)) {
        ctx->gpr[3] = policy;
        ctx->gpr[4] = factory;
        ctx->gpr[5] = proxy;
        ctx->gpr[6] = material;
        ctx->gpr[7] = ctx->gpr[8] = ctx->gpr[10] = 0;
        ctx->fpr[1] = d3_rf<M>(kNear + 4);
        D3_CALL(M, ctx, 00605E5C);
    }
    M::w32(policy + 0x24, mode);
    M::w32(policy + 0x28, bits);
    const uint32_t type = virt<M>(ctx, frame, factory, 0x28);
    const uint32_t vs = shader<M>(ctx, frame, material, kVertexType, type);
    const uint32_t ps = shader<M>(ctx, frame, material, colours ? kPixelTypeColour : kPixelType, type);
    M::w32(policy + 0x18, vs);
    M::w32(policy + 0x1C, ps);
    const uint32_t bound[3] = { M::r32(factory + 0x19C), M::r32(vs + 0x2C), M::r32(ps + 0x30) };
    for (uint32_t i = 0; i < 3; i++) {
        M::w32(f + 0x74 + 4 * i, bound[i]);
        hold<M>(bound[i]);
    }
    set_shared<M>(ctx, policy, M::r32(d), f + 0x74);
    for (uint32_t i = 3; i-- > 0;) let_go<M>(ctx, bound[i]);

    for (uint32_t index = 0; mesh = M::r32(x), (int32_t)index < (int32_t)M::r32(mesh + 0xC0); index++) {
        const uint32_t view = M::r32(d), prim = M::r32(x + 8), back = M::r32(d + 0x14);
        factory_mesh<M>(ctx, vs, mesh, index, view);
        M::w32(f + 0x70, M::r32(vs + 0x2C));
        if (!mesh_vertex::set<M>(ctx, vs + 0x6C, f + 0x70, prim, mesh, index, view)) {
            ctx->gpr[3] = vs + 0x6C;
            ctx->gpr[4] = f + 0x70;
            ctx->gpr[5] = prim;
            ctx->gpr[6] = mesh;
            ctx->gpr[7] = index;
            ctx->gpr[8] = view;
            D3_CALL(M, ctx, 01216C28);
        }
        if (M::r16(vs + 0xA6) | M::r16(vs + 0xAA)) {
            ctx->gpr[3] = vs + 164;
            ctx->gpr[4] = vs;
            ctx->gpr[5] = view + 372;
            D3_CALL(M, ctx, 00188090);
        }
        if (colours) {
            const uint32_t a = M::r16(ps + 0x136), b = M::r16(ps + 0x13A);
            if (a) pxc::copy<M>(M::r16(ps + 0x134), a, 16, prim ? prim + 0x98 : (uint32_t)kColourBlack);
            if (b) pxc::copy<M>(M::r16(ps + 0x138), b, 16, prim ? prim + 0xA8 : (uint32_t)kColourBlack);
            if (a | b) pxc::mark<M>();
        }
        factory_mesh<M>(ctx, ps, mesh, index, view);
        ctx->gpr[3] = ps + 108;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = prim;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        ctx->gpr[9] = back;
        D3_CALL(M, ctx, 00604FA8);
        ctx->gpr[3] = policy;
        ctx->gpr[4] = view;
        ctx->gpr[5] = prim;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = back;
        ctx->gpr[9] = f + 280;
        D3_CALL(M, ctx, 00604D48);
        ctx->gpr[3] = policy;
        ctx->gpr[4] = M::r32(x);
        ctx->gpr[5] = index;
        D3_CALL(M, ctx, 00604B20);
    }
    ctx->gpr[1] = sp;
}
}  // namespace base_pass
