// A particle system drawn (Unreal Engine 3's FParticleSystemSceneProxy::DrawDynamicElements) and one of its sprite emitters:
//   007205CC  the proxy's slot 0x10: every emitter's data that is for this depth group is drawn
//   00706FA8  a sprite or SubUV emitter's Render: its vertex factory's numbers, the order of its sprites where that matters,
//             and one mesh batch (on the stack, as the original has it) handed to the drawing interface's slot 0x1C
// Written into them: the emitters' small slots (01368FC0, 01368FB8, 013694E8, 01368F98, 013694C8, 00049D20, 002FD720), the
// translucent interface's slot 0x18 (012CA770), the batch's only element (00F0FA38), 0018E808, 004B9044.
#pragma once
#include "d3/matrix_inverse.h"
#include "d3/particle_free.h"
#include <initializer_list>

namespace w3as {
using w3ad::bit;
using w3ad::Frame;
using w3ad::slot_code;

enum : uint32_t {
    kOrders = 0x01A24E80,       // TArray of the sprites' order, shared by all
    kIdentity = 0x01A0C4C0,     // four rows
    kZero = 0x00706F30, kSmall = 0x00706FA4,
};

template <class M> inline uint32_t call1(ppu_context* ctx, uint32_t object, uint32_t code)
{
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}
// the emitter's slots 0x34, 0x30, 0x40, 0x2C
template <class M> inline uint32_t source(ppu_context* ctx, uint32_t e)
{
    const uint32_t code = slot_code<M>(e, 0x34);
    return code == 0x01368FC0 ? e + 0x80 : call1<M>(ctx, e, code);
}
template <class M> inline uint32_t factory(ppu_context* ctx, uint32_t e)
{
    const uint32_t code = slot_code<M>(e, 0x30);
    if (code == 0x01368FB8) return M::r32(e + 0x120);
    if (code == 0x013694E8) return M::r32(e + 0x130);
    return call1<M>(ctx, e, code);
}
template <class M> inline uint32_t kind(ppu_context* ctx, uint32_t e)
{
    const uint32_t code = slot_code<M>(e, 0x40);
    return code == 0x00049D20 ? 1 : code == 0x002FD720 ? 2 : call1<M>(ctx, e, code);
}
template <class M> inline uint32_t vertex_size(ppu_context* ctx, uint32_t e)
{
    const uint32_t code = slot_code<M>(e, 0x2C);
    if (code == 0x01368F98) return bit(M::r32(e + 0x6C), 31) ? 84 : 68;
    if (code == 0x013694C8) return bit(M::r32(e + 0x6C), 31) ? 108 : 92;
    return call1<M>(ctx, e, code);
}

// a material's blend mode (its slot 0xEC; 00187298)
template <class M> inline uint32_t blend_mode(ppu_context* ctx, uint32_t mat)
{
    const uint32_t code = slot_code<M>(mat, 0xEC);
    if (code != 0x00187298) return call1<M>(ctx, mat, code);
    return M::r32(mat + 0xA0) ? M::r32(mat + 0x9C) : M::r8(M::r32(mat + 0xA8) + 0x3CC);
}
// the drawing interface's slot 0x18: is this not for it?
template <class M> inline bool not_for(ppu_context* ctx, uint32_t pdi, uint32_t material_proxy)
{
    const uint32_t code = slot_code<M>(pdi, 0x18);
    if (code == 0x012CA770) {
        Frame f(ctx, 0x70);
        const uint32_t mat = material_lookup::material<M>(ctx, material_proxy, ctx->gpr[1]);
        const uint32_t mode = blend_mode<M>(ctx, mat);
        return mode == 0 || mode == 1 || mode == 6 || mode == 8;        // (0016CDC4: it is not translucent)
    }
    ctx->gpr[3] = pdi;
    ctx->gpr[4] = material_proxy;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3] != 0;
}

// x, y, z of a vector in the system's space, as the original adds it up: y first, then x, then z
template <class M> inline d3p_v4 turned(uint32_t v, d3p_v4 r0, d3p_v4 r1, d3p_v4 r2)
{
    const d3p_v4 a = d3p_mul(d3p_set1(d3_rf<M>(v + 4)), r1);
    const d3p_v4 b = d3p_madds(d3p_set1(d3_rf<M>(v)), r0, a);
    return d3p_madds(d3p_set1(d3_rf<M>(v + 8)), r2, b);
}

// 00706FA8, r1 as its caller has it
template <class M> inline uint32_t draw_sprites(ppu_context* ctx, uint32_t e, uint32_t proxy, uint64_t pdi64, uint64_t view64, uint64_t group)
{
    const uint32_t pdi = (uint32_t)pdi64, view = (uint32_t)view64;
    if (!bit(M::r32(e + 4), 30)) return 0;
    Frame frame(ctx, 0x290);
    const uint32_t f = (uint32_t)ctx->gpr[1], batch = f + 0x80;
    const uint32_t src = source<M>(ctx, e), vf = factory<M>(ctx, e);
    const uint32_t how = M::r32(src + 0x70);
    if (how) {
        if (how == 1 || how == 2) {
            const uint32_t code = slot_code<M>(e, 0x38);
            ctx->gpr[3] = e;
            ctx->gpr[4] = pdi64;
            ctx->gpr[5] = view64;
            ctx->gpr[6] = group;
            ctx->gpr[7] = how - 1;
            d3_icall<M>(ctx, code);
        }
        return 0;
    }
    if (not_for<M>(ctx, pdi, M::r32(e + 0x64 + (bit(M::r32(e + 4), 31) ? 4 : 0)))) return 0;

    // what the vertex factory's shaders are given
    M::w8(vf + 0x1C4, M::r8(src + 0x54));
    const uint8_t lock = M::r8(src + 0x68);
    M::w8(vf + 0x1C5, lock);
    if (lock) {
        ctx->gpr[3] = proxy;
        ctx->gpr[4] = e;
        ctx->gpr[5] = M::r32(src + 0x58);
        ctx->gpr[6] = f + 0x1A0;
        ctx->gpr[7] = f + 0x1AC;
        D3_CALL(M, ctx, 007068A8);
        w3ad::copy<M, 24>(vf + 0x1C8, f + 0x1A0);
    }
    const d3p_v4 r0 = d3p_ld3<M>(proxy + 0x10), r1 = d3p_ld3<M>(proxy + 0x20), r2 = d3p_ld3<M>(proxy + 0x30);
    const d3p_v4 at = d3p_add(turned<M>(src + 0x84, r0, r1, r2), d3p_ld3<M>(proxy + 0x40));
    const d3p_v4 way = turned<M>(src + 0x90, r0, r1, r2);
    M::w8(vf + 0x1C6, M::r8(src + 0x80));
    d3p_st3<M>(vf + 0x1E0, at);
    d3p_st3<M>(vf + 0x1EC, way);

    // the order of the sprites, where the material needs one
    const uint32_t sort = M::r32(src + 0x3C), n = M::r32(src + 8);
    uint32_t order = 0;
    if (sort) {
        const uint32_t mat = material_lookup::material<M>(ctx, M::r32(e + 0x64 + (bit(M::r32(e + 4), 31) ? 4 : 0)), ctx->gpr[1]);
        if (mat) {
            bool do_it = blend_mode<M>(ctx, mat) == 2;
            if (!do_it) do_it = blend_mode<M>(ctx, mat) == 7;
            if (!do_it) do_it = call1<M>(ctx, mat, slot_code<M>(mat, 0x48)) != 0;
            if (!do_it) {
                const uint32_t now = M::r32(src + 0x3C);
                do_it = now == 3 || now == 4;
            }
            if (do_it) {
                if ((int32_t)n > (int32_t)M::r32(kOrders + 8)) {
                    const uint32_t room = (int32_t)n < 64 ? 64 : n, data = M::r32(kOrders);
                    M::w32(kOrders + 8, room);
                    M::w32(kOrders, w3ad::app_realloc<M>(ctx, data, room * 8));
                }
                M::w32(kOrders + 4, n);
                order = M::r32(kOrders);
                ctx->gpr[3] = e;
                ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)M::r32(src + 0x3C);
                ctx->gpr[5] = M::r32(src + 0x58);
                ctx->gpr[6] = (uint64_t)(int64_t)(int32_t)M::r32(src + 8);
                ctx->gpr[7] = src + 0x10;
                ctx->gpr[8] = (uint64_t)(int64_t)(int32_t)M::r32(src + 0xC);
                ctx->gpr[9] = src + 0x1C;
                ctx->gpr[10] = view64;
                M::w64(f + 0x70, proxy + 0x10);
                M::w64(f + 0x78, order);
                D3_CALL(M, ctx, 00705FA0);
            }
        }
    }
    w3ad::copy<M, 12>(e + 0x70, view + 0x370);

    // the mesh batch: its only element is kept in it
    const float zero = d3_rf<M>(kZero);
    for (uint32_t k : { 0x130u, 0x150u, 0x154u, 0x15Cu, 0x16Cu, 0x178u, 0x180u, 0x160u }) M::w32(f + k, 0);
    M::w8(f + 0x17C, 0xFF);
    M::w32(batch + 0xC0, 1);
    M::w32(batch + 0xC4, 1);
    uint32_t flags = (M::r32(f + 0x158) & 0x001C0FFF) | 0x10020000 | 0x80000000;
    M::w32(batch + 0x80, 0);
    M::w32(batch + 0x8C, 0);
    M::w32(batch + 0x98, 0);
    M::w32(f + 0x158, flags);
    M::w32(f + 0x170, factory<M>(ctx, e));
    if (const uint32_t given = M::r32(src + 0x28)) {
        M::w32(f + 0x164, given);
        M::w32(batch + 0x9C, M::r32(src + 0x2C));
        flags = (flags & ~0x00E00000u) | 5u << 21;
        M::w16(batch + 0xA0, 2);
        M::w32(batch + 0x88, (uint32_t)d3p_fctiwz((float)(double)(int32_t)(n << 1)));
    } else {
        M::w32(f + 0x164, e);
        M::w32(batch + 0x9C, order);
        flags = (flags & ~0x00E00000u) | (kind<M>(ctx, e) & 7) << 21;
        M::w16(batch + 0xA0, 0);
        M::w32(batch + 0x88, n);
        if (bit(M::r32(vf + 0x1F8), 30)) flags = (flags & ~0x00E00000u) | 4u << 21;
    }
    M::w32(f + 0x158, flags);
    M::w16(f + 0x168, (uint16_t)vertex_size<M>(ctx, e));
    if (M::r32(src + 0x58) == 1) {
        M::move(batch, proxy + 0x10, 64);
        V4 m[4], inv[4];
        for (uint32_t k = 0; k < 4; k++) m[k] = v4_ld<M>(proxy + 0x10 + 16 * k);
        d3_matrix_inverse(m, v4_splat(M::overlay ? d3_rf<M>(0x00706FA0) : 1.0f), inv);
        for (uint32_t k = 0; k < 4; k++) v4_st<M>(batch + 0x40 + 16 * k, inv[k]);
    } else {
        M::move(batch, kIdentity, 64);
        M::move(batch + 0x40, kIdentity, 64);
    }
    M::w32(batch + 0x84, 0);
    M::w32(batch + 0x90, 0);
    M::w32(batch + 0x94, n * 4 - 1);
    const uint32_t mirrored = !(d3_rf<M>(proxy + 0x50) >= zero);
    const float limit = d3_rf<M>(e + 8);
    M::w32(f + 0x174, M::r32(e + 0x64));
    flags &= ~0x571C1000u;
    flags |= mirrored << 30 | bit(M::r32(proxy + 0x9C), 31) << 28 | ((uint32_t)group & 7) << 18;
    M::w32(f + 0x158, flags);
    uint32_t near_by = 0;
    if (!(fabsf(limit) < d3_rf<M>(kSmall))) {
        const uint32_t info = M::r32(proxy + 4);
        const float ox = d3_rf<M>(info + 0x3C), oy = d3_rf<M>(info + 0x40), oz = d3_rf<M>(info + 0x44), radius = d3_rf<M>(info + 0x54);
        const float dy = oy - d3_rf<M>(view + 0x374), dx = ox - d3_rf<M>(view + 0x370), dz = oz - d3_rf<M>(view + 0x378);
        float sq = dy * dy;
        sq = d3p_fmadds(dx, dx, sq);
        sq = d3p_fmadds(dz, dz, sq);
        if (!(limit <= zero)) {
            const float lod = d3_rf<M>(view + 0x4F0);
            near_by = !(radius * radius <= (limit * sq) * (lod * lod));
        }
    }
    flags = (flags & ~0x8000u) | near_by << 15;
    M::w32(f + 0x158, flags);
    // three colours and a word the original hands over too
    const uint32_t one = 0x3F800000;
    const uint32_t colours[12] = { one, 0, 0, one, one, one, 0, one, one, one, one, one };
    for (uint32_t k = 0; k < 12; k++) M::w32(f + 0x1B8 + 4 * k, colours[k]);
    M::w32(f + 0x190, 0);
    uint32_t drawn;
    {
        Frame g(ctx, 0x70);             // (004B9044)
        const uint32_t code = slot_code<M>(pdi, 0x1C);
        ctx->gpr[3] = pdi64;
        ctx->gpr[4] = batch;
        ctx->gpr[6] = f + 0x1C8;
        ctx->gpr[7] = f + 0x1D8;
        ctx->gpr[8] = M::r32(proxy + 4);
        ctx->gpr[9] = 0;
        ctx->gpr[10] = f + 0x190;
        d3_icall<M>(ctx, code);
        drawn = (uint32_t)ctx->gpr[3];
    }
    if (const uint32_t heap = M::r32(f + 0x130)) {
        M::w32(f + 0x140, 0);
        M::w32(f + 0x144, 0);
        w3af::app_free<M>(ctx, heap);
    }
    return drawn;
}

// is the component's owner selected? (no owner: 1). Only asked because it may be code of any kind; nothing is done with it.
template <class M> inline void ask_selected(ppu_context* ctx, uint32_t proxy)
{
    const uint32_t owner = M::r32(proxy + 0x94);
    if (!owner) return;
    const uint32_t code = slot_code<M>(owner, 0xD8);
    if (code != 0x000CC6EC) call1<M>(ctx, owner, code);
}

// 007205CC, r1 as its caller has it
template <class M> inline void draw_system(ppu_context* ctx, uint32_t proxy, uint64_t pdi, uint64_t view64, uint64_t group)
{
    const uint32_t view = (uint32_t)view64;
    Frame frame(ctx, 0xE0);
    const uint32_t flags = M::r32(proxy + 0x74);
    bool listed = false;                // is this view one of those with a depth group of their own?
    if (bit(flags, 22)) {
        const uint32_t list = M::r32(proxy + 0x78), end = list + M::r32(proxy + 0x7C) * 4, owner = M::r32(view + 0x14);
        for (uint32_t p = list; p < end && !listed; p += 4) listed = M::r32(p) == owner;
    }
    const uint32_t mine = listed ? flags >> 15 & 7 : flags >> 18 & 7;
    if (mine == (uint32_t)group) {
        uint32_t d = M::r32(proxy + 0xA4);
        if (d)
            for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(d + 8); i++) {
                const uint32_t e = M::r32(M::r32(d + 4) + i * 4);
                if (!e || !bit(M::r32(e + 4), 30)) continue;
                M::w32(d + 0x18, i);
                const uint32_t code = slot_code<M>(e, 0x18);
                M::w32(e + 0xC, proxy);
                if (code == 0x00706FA8) draw_sprites<M>(ctx, e, proxy, pdi, view64, group);
                else {
                    ctx->gpr[3] = e;
                    ctx->gpr[4] = proxy;
                    ctx->gpr[5] = pdi;
                    ctx->gpr[6] = view64;
                    ctx->gpr[7] = group;
                    d3_icall<M>(ctx, code);
                }
                d = M::r32(proxy + 0xA4);
            }
    }
    // (the bounds are drawn by a function that does nothing: 00018EF0)
    ask_selected<M>(ctx, proxy);
    if (!bit(M::r32(M::r32(proxy + 4) + 0x34), 10)) return;
    const uint32_t code = slot_code<M>(proxy, 0x70);
    ctx->gpr[3] = (uint32_t)ctx->gpr[1] + 0x8C;
    ctx->gpr[4] = proxy;
    d3_icall<M>(ctx, code);
    ask_selected<M>(ctx, proxy);
}

}  // namespace w3as
