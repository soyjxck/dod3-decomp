/*
 * Material parameters by name, as the render thread looks them up: the value
 * of a scalar, vector or texture parameter of a material's render proxy, and
 * the shaders (FMaterial) a proxy draws with.
 *
 * A proxy is the render side of a material (a UMaterial's own) or of a material
 * instance. An instance's holds three short lists of parameters; a name
 * that is not there is asked of the parent's proxy, and so on up to the
 * material, which knows none. Recorded calls walk 0 to 3 parents.
 *
 *   find<M, Scalar>(ctx, proxy, name, out, context, sp)
 *       = the proxy's virtual slot 8 (Vector: 4, Texture: 0xC), result r3
 *   Chain<M> c; c.begin(proxy);  c.find<Scalar>(ctx, name, out, context, sp)
 *       the same for many names of one proxy: the walk up the parents is done
 *       once. Only for the length of one call, on the render thread: nothing
 *       it keeps can change there.
 *   material<M>(ctx, proxy, sp)
 *       = virtual slot 0, the FMaterial
 *
 * `out` and `context` are the 64-bit registers r5 and r6 as they came. `sp` is
 * the r1 the virtual function would be called with. A proxy of a class not known
 * here goes to its own virtual function, as before.
 *
 * Written from the executable: 00252AA0, 00252BDC, 00252D04, 00252E14 (the
 * instance's), 00FD6474, 00FD6548, 00FD6680, 00FD6768 (the material's),
 * 00208C68, 002020B4 (owner's proxy), 0020237C, 00200074 (which resource).
 */
#pragma once
#include "cpu/decomp.h"

namespace material_lookup {
enum : uint32_t {
    /* vtables of proxies */
    kProxyInstance = 0x0165AA70, kProxyTimeVarying = 0x0165ABC8, kProxyMaterial = 0x0165A9F4,
    /* vtables of their owners */
    kInstance = 0x0164D180, kInstanceConstant = 0x0164D3A8, kInstanceTimeVarying = 0x0164D5D0,
    kMaterial = 0x0164CF50, kDecalMaterial = 0x01651440,
    kEngine = 0x01999164,       /* the engine object's address is kept here */
    /* an instance's proxy */
    kParent = 0x5C, kOwner = 0x60, kSelected = 0x68, kHovered = 0x6C,
    /* a material's proxy */
    kMatOwner = 0x58,
};

/* The three lists: elements, count, size of an element, virtual slot. An
 * element starts with the name (8 bytes); the value is at 8. */
struct Vector { enum : uint32_t { slot = 0x4, arr = 0x74, cnt = 0x78, size = 24, index = 0 }; };
struct Scalar { enum : uint32_t { slot = 0x8, arr = 0x80, cnt = 0x84, size = 12, index = 1 }; };
struct Texture { enum : uint32_t { slot = 0xC, arr = 0x8C, cnt = 0x90, size = 12, index = 2 }; };

/* The element with this name, or 0. */
template <class M, class K> inline uint32_t element(uint32_t at, int32_t n, uint64_t name)
{
    const uint64_t raw = __builtin_bswap64(name);
    for (; n > 0; n--, at += K::size) {
        uint64_t v;
        M::rd(at, &v, 8);
        if (v == raw) return at;
    }
    return 0;
}
/* The element's value to `out`. False: a texture parameter with no texture. */
template <class M, class K> inline bool value(uint32_t at, uint32_t out)
{
    if constexpr (K::index == Vector::index) {
        M::move(out, at + 8, 16);
    } else if constexpr (K::index == Scalar::index) {
        M::w32(out, M::r32(at + 8));
    } else {
        const uint32_t t = M::r32(at + 8);
        if (!t) return false;
        M::w32(out, M::r32(t + 0xA8));
    }
    return true;
}

/* Virtual 0x174 of a material or an instance: its proxy (normal, selected, hovered). */
template <class M> inline uint32_t proxy_of(ppu_context* ctx, uint32_t owner, uint32_t selected, uint32_t hovered, uint64_t sp)
{
    const uint32_t vt = M::r32(owner);
    uint32_t off;
    if (vt == kInstanceConstant || vt == kInstanceTimeVarying || vt == kInstance) off = 0x1F8;
    else if (vt == kMaterial || vt == kDecalMaterial) off = 0x638;
    else {
        const uint32_t code = M::r32(M::r32(vt + 0x174));
        if (code == 0x00208C68) off = 0x1F8;
        else if (code == 0x002020B4) off = 0x638;
        else {
            const uint64_t r1 = ctx->gpr[1];
            ctx->gpr[1] = sp;
            ctx->gpr[3] = owner;
            ctx->gpr[4] = selected;
            ctx->gpr[5] = hovered;
            d3_icall<M>(ctx, code);
            ctx->gpr[1] = r1;
            return (uint32_t)ctx->gpr[3];
        }
    }
    return M::r32(owner + off + 4 * (selected ? 1 : hovered ? 2 : 0));
}

/* Is any of a resource's four words at 0x6C set? (its shader map's id) */
template <class M> inline bool any_id(uint32_t res)
{
    return (M::r32(res + 0x6C) | M::r32(res + 0x70) | M::r32(res + 0x74) | M::r32(res + 0x78)) != 0;
}
/* 00200074, virtual 0x1B0 of a material: which of its two resources is used. */
template <class M> inline int32_t resource_index(uint32_t mat)
{
    if (!(M::r32(mat + 0x5C) >> 31)) return 0;
    int32_t i = M::r32(0x01A12E2C) == 0;
    if (M::r32(0x019BD6BC)) i = (int32_t)M::r32(0x01A12C58);
    const uint32_t res = M::r32(mat + ((uint32_t)i << 2) + 0x630);
    const int32_t other = i == 0;
    if (!res) return other;
    if (any_id<M>(res)) return i;
    const uint32_t res2 = M::r32(((mat & ~4u) | (other ? 4u : 0u)) + 0x630);
    if (!res2) return i;
    return any_id<M>(res2) ? other : i;
}
/* 0020237C with type 2: that resource. */
template <class M> inline uint32_t resource(uint32_t mat) { return M::r32(mat + ((uint32_t)resource_index<M>(mat) << 2) + 0x630); }

/* The resource of a material's proxy if it can be drawn with (it nearly always
 * can); 0: let the proxy's own virtual function do it (nothing is written). */
template <class M> inline uint32_t usable_resource(uint32_t proxy)
{
    const uint32_t mat = M::r32(proxy + kMatOwner), vt = M::r32(mat);
    if (vt != kMaterial && vt != kDecalMaterial) return 0;
    const uint32_t res = resource<M>(mat);
    return res && M::r32(res + 0x68) ? res : 0;
}
/* A material's proxy asked for a parameter, once its resource is known to be usable. */
template <class M, class K> inline uint32_t material_has(uint64_t name, uint32_t out)
{
    if constexpr (K::index == Vector::index) {
        if (name == M::r64(0x001837C8)) {       /* (one name is the engine's own colour) */
            M::move(out, M::r32(kEngine) + 0x5DC, 16);
            return 1;
        }
    }
    return 0;
}

/* The proxy's own virtual function. */
template <class M> inline uint32_t ask(ppu_context* ctx, uint32_t proxy, uint32_t vt, uint32_t slot, uint64_t name, uint64_t out,
                                       uint64_t context, uint64_t sp)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t code = M::r32(M::r32(vt + slot));
    ctx->gpr[1] = sp;
    ctx->gpr[3] = proxy;
    ctx->gpr[4] = name;
    ctx->gpr[5] = out;
    ctx->gpr[6] = context;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = r1;
    return (uint32_t)ctx->gpr[3];
}

/* One step up from an instance's proxy; 0: it has no parent. `sp` becomes the
 * one the parent's proxy is called with. */
template <class M> inline uint32_t parent_proxy(ppu_context* ctx, uint32_t proxy, uint64_t& sp)
{
    const uint32_t parent = M::r32(proxy + kParent);
    if (!parent) return 0;
    sp -= 0xA0;
    return proxy_of<M>(ctx, parent, M::r32(proxy + kSelected), M::r32(proxy + kHovered), sp);
}

/* An instance's proxy's virtual slot K::slot; `known`: it is one, its vtable need not be read. */
template <class M, class K> inline uint32_t find_from(ppu_context* ctx, uint32_t proxy, bool known, uint64_t name, uint64_t out,
                                                      uint64_t context, uint64_t sp)
{
    for (;; known = false) {
        const uint32_t vt = known ? (uint32_t)kProxyInstance : M::r32(proxy);
        if (__builtin_expect(vt != kProxyInstance, 0)) {
            if (vt == kProxyMaterial && usable_resource<M>(proxy)) return material_has<M, K>(name, (uint32_t)out);
            return ask<M>(ctx, proxy, vt, K::slot, name, out, context, sp);
        }
        const int32_t n = (int32_t)M::r32(proxy + K::cnt);
        if (n > 0) {
            const uint32_t e = element<M, K>(M::r32(proxy + K::arr), n, name);
            if (e && value<M, K>(e, (uint32_t)out)) return 1;
        }
        proxy = parent_proxy<M>(ctx, proxy, sp);
        if (!proxy) return 0;
    }
}
template <class M, class K> inline uint32_t find(ppu_context* ctx, uint32_t proxy, uint64_t name, uint64_t out, uint64_t context, uint64_t sp)
{
    return find_from<M, K>(ctx, proxy, false, name, out, context, sp);
}

/* The same for many names of one proxy (see the top). Each list and each step
 * up is read when a name first gets there. */
template <class M> struct Chain {
    enum { kLevels = 6, kMore = 0, kNothing, kUsable, kOther };
    struct Level {
        uint32_t proxy;
        uint32_t arr[3];
        int32_t n[3];           /* -1: not read yet */
    };
    Level lv[kLevels];
    int levels, end;            /* what is above the last level: kMore not looked yet, kNothing, kUsable a material, kOther */
    uint32_t top;               /* kOther: the proxy there, */
    uint32_t top_vt;            /* its vtable, */
    int up;                     /* and how many levels up it is */

    inline void begin(uint32_t proxy)
    {
        levels = 0;
        end = kMore;
        look(proxy, 0);
    }
    template <class K> inline uint32_t find(ppu_context* ctx, uint64_t name, uint64_t out, uint64_t context, uint64_t sp)
    {
        for (int i = 0;; i++) {
            if (i == levels) {
                if (end == kMore) climb(ctx, sp);
                if (i == levels) break;
            }
            Level& l = lv[i];
            if (l.n[K::index] < 0) {
                const int32_t n = (int32_t)M::r32(l.proxy + K::cnt);
                l.n[K::index] = n > 0 ? n : 0;
                if (n > 0) l.arr[K::index] = M::r32(l.proxy + K::arr);
            }
            if (l.n[K::index]) {
                const uint32_t e = element<M, K>(l.arr[K::index], l.n[K::index], name);
                if (e && value<M, K>(e, (uint32_t)out)) return 1;
            }
        }
        if (end == kNothing) return 0;
        if (end == kUsable) return material_has<M, K>(name, (uint32_t)out);
        return find_top<K>(ctx, name, out, context, sp - 0xA0 * (uint64_t)up);
    }

private:
    inline void look(uint32_t proxy, int depth)     /* what is this proxy, `depth` steps up? */
    {
        const uint32_t vt = M::r32(proxy);
        if (vt == kProxyInstance && levels < kLevels) {
            Level& l = lv[levels++];
            l.proxy = proxy;
            l.n[0] = l.n[1] = l.n[2] = -1;
        } else if (vt == kProxyMaterial && usable_resource<M>(proxy)) {
            end = kUsable;
        } else {
            end = kOther;
            top = proxy;
            top_vt = vt;
            up = depth;
        }
    }
    __attribute__((noinline)) void climb(ppu_context* ctx, uint64_t sp)
    {
        const int depth = levels;
        uint64_t at = sp - 0xA0 * (uint64_t)(depth - 1);
        const uint32_t p = parent_proxy<M>(ctx, lv[depth - 1].proxy, at);
        if (p) look(p, depth);
        else end = kNothing;
    }
    template <class K> __attribute__((noinline)) uint32_t find_top(ppu_context* ctx, uint64_t name, uint64_t out, uint64_t context, uint64_t sp)
    {
        if (top_vt == kProxyInstance) return find_from<M, K>(ctx, top, true, name, out, context, sp);
        return ask<M>(ctx, top, top_vt, K::slot, name, out, context, sp);
    }
};

/* 00252AA0, an instance's virtual slot 0: the resource to draw with. */
template <class M> inline uint32_t material_from(ppu_context* ctx, uint32_t proxy, bool known, uint64_t sp)
{
    for (;; known = false) {
        if (!known) {
            const uint32_t vt = M::r32(proxy);
            if (vt == kProxyMaterial) {
                const uint32_t res = usable_resource<M>(proxy);
                if (res) return res;
            }
            if (vt != kProxyInstance && vt != kProxyTimeVarying) {
                const uint64_t r1 = ctx->gpr[1];
                const uint32_t code = M::r32(M::r32(vt));
                ctx->gpr[1] = sp;
                ctx->gpr[3] = proxy;
                d3_icall<M>(ctx, code);
                ctx->gpr[1] = r1;
                return (uint32_t)ctx->gpr[3];
            }
        }
        const uint32_t owner = M::r32(proxy + kOwner);
        sp -= 0x70;
        uint32_t from;
        if (M::r32(owner + 0x1E4) >> 31) {          /* it has resources of its own */
            uint32_t i = 0;
            if (M::r32(owner + 0x5C) >> 31) {
                i = M::r32(0x01A12E2C) == 0;
                if (M::r32(0x019BD6BC)) i = M::r32(0x01A12C58);
            }
            uint32_t res = M::r32(owner + (i << 2) + 0x1F0);
            if (!res) res = M::r32(((owner & ~4u) | (i == 0 ? 4u : 0u)) + 0x1F0);
            if (res && M::r32(res + 0x68)) return res;
            from = M::r32(M::r32(kEngine) + 0xE8);  /* the default material */
        } else {
            from = M::r32(proxy + kParent);
        }
        proxy = proxy_of<M>(ctx, from, M::r32(proxy + kSelected), M::r32(proxy + kHovered), sp);
    }
}
template <class M> inline uint32_t material(ppu_context* ctx, uint32_t proxy, uint64_t sp) { return material_from<M>(ctx, proxy, false, sp); }
}  // namespace material_lookup
