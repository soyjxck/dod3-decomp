/*
 * Drawing depth alone, and the shadow depth of meshes drawn the same way: what is set once for a policy (0061A338, 0061A61C)
 * and for each mesh (0061A1E8, 0061A4F4), and a whole mesh that is drawn at once (006B08A8).
 *
 * Two policies, both as mesh_policy.h starts them. The plain one, for solid materials: +18 vertex shader; it uses the vertex
 * factory's streams for positions alone (+D8 12 bytes each, their number at +198, its declaration at +1A0). The other: +18 is
 * there a pixel shader, +1C vertex shader, +20 pixel shader; all the streams (+14, number at +D4, declaration +19C).
 */
#pragma once
#include "d3/base_pass.h"
#include "d3/base_pass_mesh.h"
#include "d3/draw_list.h"
#include "d3/mesh_light.h"
#include "d3/mesh_vertex_params.h"
#include "d3/ptr_map.h"

namespace depth_pass {
enum : uint32_t {
    kPlainVertex = 0x01AE7030,      /* the plain policy's vertex shader's type */
    kBias = 0x0008B6F0,
};

/* 008B593C for each of the streams for positions alone: base_pass::streams with other places. */
template <class M> inline void position_streams(ppu_context* ctx, uint64_t frame, uint32_t factory)
{
    const uint32_t n = M::r32(factory + 0x198);
    if (!n) return;
    bool any = false;
    uint32_t e = factory + 0xD8, s = draw::kStreams;
    for (uint32_t i = 0; i < n; i++, e += 12, s += 20) {
        const uint32_t now = M::r32(M::r32(e) + 0x14), stride = M::r32(e + 4), instanced = M::r32(e + 8);
        const uint32_t divider = M::r32(factory + 0x1BC), instances = M::r32(factory + 0x1C0);
        const uint32_t old = M::r32(s);
        const uint32_t refs = old ? M::r32(old + 4) : 1;
        if (__builtin_expect(old != now ? (old && refs == 1) || (!old && !now) : !refs, 0)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = i;
            ctx->gpr[4] = now;
            ctx->gpr[5] = stride;
            ctx->gpr[6] = 0;
            ctx->gpr[7] = instanced;
            ctx->gpr[8] = divider;
            ctx->gpr[9] = instances;
            D3_CALL(M, ctx, 008B593C);
            continue;
        }
        if (old != now) {
            M::w32(s, now);
            if (now) M::w32(now + 4, M::r32(now + 4) + 1);
            if (old) M::w32(old + 4, M::r32(old + 4) - 1);
        }
        M::w32(s + 4, stride);
        M::w32(s + 8, 0);
        M::w32(s + 0xC, instanced);
        M::w32(s + 0x10, divider);
        M::w32(0x0199E75C, instances);
        any = true;
    }
    if (any) M::w64(draw::kDirty, M::r64(draw::kDirty) | 3);
}

/* 01217B98 of a vertex shader whose parameters start at +6C. context: on the stack. */
template <class M> inline void vertex_values(ppu_context* ctx, uint64_t frame, uint32_t vs, uint32_t material, uint32_t proxy, uint32_t context)
{
    const uint32_t vertex = M::r32(vs + 0x2C), set = M::r32(material + 0x68) + 252;
    ctx->gpr[1] = frame;
    if (__builtin_expect(!base_pass::vertex_values<M>(ctx, frame, vs + 0x6C, set, context, proxy + 48), 0)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = vs + 0x6C;
        ctx->gpr[4] = vertex;
        ctx->gpr[5] = set;
        ctx->gpr[6] = context;
        ctx->gpr[7] = proxy + 48;
        D3_CALL(M, ctx, 01217B98);
    }
}

/* base_pass::factory_set, with the skinned mesh's written out. */
template <class M> inline void factory_set(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t factory, uint32_t view)
{
    const uint32_t p = M::r32(shader + 0x64);
    if (!p) return;
    const uint32_t vt = M::r32(p);
    if (vt == 0x0165A1E0) return;
    ctx->gpr[1] = frame;
    if (vt == 0x016563C4 && skin_vertex::bones<M>(ctx, p, shader, factory)) return;
    ctx->gpr[1] = frame;
    ctx->gpr[3] = p;
    ctx->gpr[4] = shader;
    ctx->gpr[5] = factory;
    ctx->gpr[6] = view;
    d3_icall<M>(ctx, M::r32(M::r32(vt + 0x10)));
}

/* 0061A338(policy, view, bound shader state). r1 as it is entered with. */
template <class M> inline void shared(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t state)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xE0;
    const uint32_t f = (uint32_t)frame;
    const uint32_t vs = M::r32(policy + 0x1C), factory = M::r32(policy + 4), proxy = M::r32(policy + 8), material = M::r32(policy + 0xC);
    ctx->gpr[1] = frame;
    factory_set<M>(ctx, frame, vs, factory, view);
    base_pass::context<M>(f + 0x8C, proxy, material, view);
    vertex_values<M>(ctx, frame, vs, material, proxy, f + 0x8C);
    if (M::r32(policy + 0x18)) {
        const uint32_t ps = M::r32(policy + 0x20);
        base_pass::context<M>(f + 0x70, M::r32(policy + 8), M::r32(policy + 0xC), view);
        ctx->gpr[1] = frame;
        if (__builtin_expect(!base_pass::pixel_values<M>(ctx, ps + 0x64, ps, f + 0x70, 0), 0)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = ps + 0x64;
            ctx->gpr[4] = ps;
            ctx->gpr[5] = f + 0x70;
            ctx->gpr[6] = 0;
            D3_CALL(M, ctx, 00605AC8);
        }
    }
    base_pass::streams<M>(ctx, frame, factory);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 008B3D00);
    ctx->gpr[1] = sp;
}

/* 0061A61C, the same for the plain policy. */
template <class M> inline void shared_plain(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t state)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xC0;
    const uint32_t f = (uint32_t)frame;
    const uint32_t vs = M::r32(policy + 0x18), factory = M::r32(policy + 4), proxy = M::r32(policy + 8), material = M::r32(policy + 0xC);
    ctx->gpr[1] = frame;
    factory_set<M>(ctx, frame, vs, factory, view);
    base_pass::context<M>(f + 0x70, proxy, material, view);
    vertex_values<M>(ctx, frame, vs, material, proxy, f + 0x70);
    position_streams<M>(ctx, frame, factory);
    ctx->gpr[1] = frame;
    ctx->gpr[3] = state;
    D3_CALL(M, ctx, 008B3D00);
    ctx->gpr[1] = sp;
}

/* 0061A1E8, and 0061A4F4 for the plain policy: (policy, view, scene info or 0, mesh, element, back faces?, what 00604D48 gets). */
template <class M, bool kPlain>
inline void mesh(ppu_context* ctx, uint32_t policy, uint32_t view, uint64_t info, uint32_t mesh, uint64_t index, uint64_t back, uint64_t last)
{
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xC0;
    const uint32_t f = (uint32_t)frame, vs = M::r32(policy + (kPlain ? 0x18 : 0x1C));
    ctx->gpr[1] = frame;
    base_pass::factory_mesh<M>(ctx, vs, mesh, (uint32_t)index, view);
    M::w32(f + 0x70, M::r32(vs + 0x2C));
    ctx->gpr[1] = frame;
    if (!mesh_vertex::set<M>(ctx, vs + 0x6C, f + 0x70, (uint32_t)info, mesh, (uint32_t)index, view)) {
        ctx->gpr[1] = frame;
        ctx->gpr[3] = vs + 0x6C;
        ctx->gpr[4] = f + 0x70;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        D3_CALL(M, ctx, 01216C28);
    }
    mesh_light::screen_size<M>(ctx, f - 0xC0, vs + 0xA4, vs, view + 372);
    if (!kPlain && M::r32(policy + 0x18)) {
        const uint32_t ps = M::r32(policy + 0x20);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = ps + 0x64;
        ctx->gpr[4] = ps;
        ctx->gpr[5] = info;
        ctx->gpr[6] = mesh;
        ctx->gpr[7] = index;
        ctx->gpr[8] = view;
        ctx->gpr[9] = back;
        D3_CALL(M, ctx, 00604FA8);
    }
    ctx->gpr[1] = frame;
    ctx->gpr[3] = policy;
    ctx->gpr[4] = view;
    ctx->gpr[5] = info;
    ctx->gpr[6] = mesh;
    ctx->gpr[7] = index;
    ctx->gpr[8] = back;
    ctx->gpr[9] = last;
    D3_CALL(M, ctx, 00604D48);
    ctx->gpr[1] = sp;
}

/* 00604B20 */
template <class M> inline void draw_element(ppu_context* ctx, uint64_t frame, uint32_t policy, uint32_t mesh, uint64_t index)
{
    ctx->gpr[1] = frame;
    ctx->gpr[3] = policy;
    ctx->gpr[4] = mesh;
    ctx->gpr[5] = index;
    D3_CALL(M, ctx, 00604B20);
}

/* Is the object in the view's list of those that fade (a map of its state's)? */
template <class M> inline bool fading(uint32_t state, uint32_t info)
{
    const uint32_t key = M::r32(info + 8);
    return ptr_map::find<M, 28>(state + 0x304, key, ptr_map::hash(key)) != 0xFFFFFFFFu;
}

/* 001829CC: does the material move its vertices? */
template <class M> inline bool moves(uint32_t material, uint32_t owner) { return (M::r32(material + 0x94) >> 27 & 1) || M::r8(owner + 0x3CE); }

/* The default material's proxy. */
template <class M> inline uint32_t standard(ppu_context* ctx, uint64_t frame)
{
    return material_lookup::proxy_of<M>(ctx, M::r32(M::r32(material_lookup::kEngine) + 0xE8), 0, 0, frame);
}

/* 006B08A8(view, what is wanted { high word: 0 solid only, 2 a blend mode 6 only, else all; low word: keep }, mesh, back
 * faces?, -, scene info or 0). r1 as it is entered with. Answers whether it was drawn; -1: the lifted body has to do it
 * (a material of a class not known), nothing is done yet. */
template <class M>
inline int draw(ppu_context* ctx, uint32_t view, int32_t wanted, uint32_t keep, uint32_t mesh_, uint64_t back, uint64_t info)
{
    if (!(M::r32(mesh_ + 0xD8) >> 17 & 1)) return 0;
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x130;
    const uint32_t f = (uint32_t)frame;
    uint32_t proxy = M::r32(mesh_ + 0xF4);
    const uint32_t material = material_lookup::material<M>(ctx, proxy, frame);
    if (M::r32(material) != mesh_policy::kMaterialVtable) return -1;
    const uint32_t owner = M::r32(material + mesh_policy::kOwner);
    const bool fixed = M::r32(material + 0xA0) != 0;
    const uint32_t blend = fixed ? M::r32(material + 0x9C) : M::r8(owner + 0x3CC);
    const uint32_t state = M::r32(view + 4);
    const bool fades = state && (uint32_t)info && fading<M>(state, (uint32_t)info);
    ctx->gpr[1] = frame;
    if (!blend && M::r32(M::r32(mesh_ + 0xF0) + 0x198) && !(M::r32(owner + 0x624) >> 28 & 1) && !moves<M>(material, owner) && !fades) {
        const uint32_t policy = f + 0x88, factory = M::r32(mesh_ + 0xF0);
        proxy = standard<M>(ctx, frame);
        const uint32_t plain = material_lookup::material<M>(ctx, proxy, frame);
        const float bias = d3_rf<M>(kBias);
        M::w32(policy + 0x10, 0);       /* (its bits are set in what was there) */
        if (!mesh_policy::make<M>(policy, factory, proxy, plain, false, false, bias, false)) {
            ctx->gpr[3] = policy;
            ctx->gpr[4] = factory;
            ctx->gpr[5] = proxy;
            ctx->gpr[6] = plain;
            ctx->gpr[7] = ctx->gpr[8] = ctx->gpr[10] = 0;
            ctx->fpr[1] = bias;
            D3_CALL(M, ctx, 00605E5C);
        }
        M::w32(policy, mesh_policy::kVtable);
        const uint32_t vs = base_pass::shader<M>(ctx, frame, plain, kPlainVertex, base_pass::virt<M>(ctx, frame, factory, 0x28));
        M::w32(policy + 0x18, vs);
        const uint32_t bound[2] = { M::r32(factory + 0x1A0), M::r32(vs + 0x2C) };
        for (uint32_t i = 0; i < 2; i++) {
            M::w32(f + 0x70 + 4 * i, bound[i]);
            base_pass::hold<M>(bound[i]);
        }
        M::w32(f + 0x78, 0);
        shared_plain<M>(ctx, policy, view, frame + 0x70);
        for (uint32_t i = 2; i-- > 0;) base_pass::let_go<M>(ctx, bound[i]);
        for (int32_t i = 0; i < (int32_t)M::r32(mesh_ + 0xC0); i++) {
            mesh<M, true>(ctx, policy, view, info, mesh_, (uint64_t)(int64_t)i, back, frame + 200);
            draw_element<M>(ctx, frame, policy, mesh_, (uint64_t)(int64_t)i);
        }
        ctx->gpr[1] = sp;
        return 1;
    }
    ctx->gpr[1] = sp;
    if (mesh_policy::translucent(blend)) return 0;
    const bool holes = (fixed && M::r32(material + 0x9C) == 1 ? M::r32(material + 0xA4) != 0 : M::r32(owner + 0x628) >> 16 & 1) || fades;
    if (wanted == 0 ? holes : wanted == 2 && blend != 6) return 0;
    ctx->gpr[1] = frame;
    uint32_t used = material;
    if (!holes && !(M::r32(owner + 0x624) >> 28 & 1) && !moves<M>(material, owner)) {
        proxy = standard<M>(ctx, frame);
        used = material_lookup::material<M>(ctx, proxy, frame);
    }
    const uint32_t policy = f + 0xA4, factory = M::r32(mesh_ + 0xF0);
    M::w32(policy + 0x10, 0);       /* (its bits are set in what was there) */
    ctx->gpr[3] = policy;
    ctx->gpr[4] = factory;
    ctx->gpr[5] = proxy;
    ctx->gpr[6] = used;
    ctx->gpr[7] = 0;
    ctx->gpr[8] = fades;
    ctx->gpr[9] = keep;
    D3_CALL(M, ctx, 006096B0);
    const uint32_t vs = M::r32(policy + 0x1C);
    const uint32_t bound[3] = { M::r32(factory + 0x19C), M::r32(vs + 0x2C), M::r32(policy + 0x18) ? M::r32(M::r32(policy + 0x20) + 0x30) : 0 };
    for (uint32_t i = 0; i < 3; i++) {
        M::w32(f + 0x7C + 4 * i, bound[i]);
        base_pass::hold<M>(bound[i]);
    }
    shared<M>(ctx, policy, view, frame + 0x7C);
    for (uint32_t i = 3; i-- > 0;) base_pass::let_go<M>(ctx, bound[i]);
    for (int32_t i = 0; i < (int32_t)M::r32(mesh_ + 0xC0); i++) {
        mesh<M, false>(ctx, policy, view, info, mesh_, (uint64_t)(int64_t)i, back, frame + 201);
        draw_element<M>(ctx, frame, policy, mesh_, (uint64_t)(int64_t)i);
    }
    ctx->gpr[1] = sp;
    return 1;
}
}  // namespace depth_pass
