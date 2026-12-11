// D3FN 0076DE50 AddSubject ret=none unused=r3,f1 depth=4
// FProjectedShadowInfo::AddSubjectPrimitive: (shadow, object's scene info, views) adds an object to what a shadow is drawn
// from, once. Where the object has static meshes near enough to be drawn as they are, they go to the shadow's list of
// meshes (+530, 12 bytes each: material proxy, mesh, is it two-sided) and to the views' bits of meshes wanted for
// shadows (view +5D0); else the object goes to the list of objects drawn one by one (+518).
//
// The material is asked through virtual calls; for the class with the vtable 0163A2A8 they are reads here.
// f1 stays unused=: the original's is scratch of the view loop's distances or what the material's virtual calls leave,
// read here through material_lookup.h and mesh_policy.h.
#include "d3/material_lookup.h"
#include "d3/mesh_policy.h"
#include "d3/shadow_object.h"
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;

// A word of a bit array that lies in the object itself (at `inside`), or where `at` says. index / 32 as the engine
// rounds it: toward zero.
template <class M> inline uint32_t bit_word(uint32_t at, uint32_t inside, uint32_t index)
{
    const uint32_t p = M::r32(at);
    return (p ? p : inside) + (uint32_t)((int32_t)index / 32) * 4;
}

template <class M> inline uint32_t vcall(ppu_context* ctx, uint32_t o, uint32_t slot)
{
    ctx->gpr[3] = o;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(o) + slot)));
    return (uint32_t)ctx->gpr[3];
}

// How far away the box of an object is, squared; 0 inside it, or where the view has no place.
template <class M> inline float distance2(uint32_t info, uint32_t view)
{
    const float zero = d3_rf<M>(0x00089B90);
    if (d3_rf<M>(view + 0x37C) <= zero) return zero;
    float d = zero;
    for (int i = 0; i < 3; i++) {
        const float o = d3_rf<M>(info + 0x3C + i * 4), e = d3_rf<M>(info + 0x48 + i * 4), at = d3_rf<M>(view + 0x370 + i * 4);
        const float lo = o - e, hi = o + e;
        float away;
        if (!(at >= lo)) away = at - lo;
        else if (!(at <= hi)) away = at - hi;
        else continue;
        d = i ? fma1(away, away, d) : away * away;
    }
    return d;
}

// Is a mesh drawn into shadows at all, by its material, and with which proxy? r28 of the original; 0: no.
template <class M> uint32_t drawn_with(ppu_context* ctx, uint32_t proxy, bool& two_sided, uint64_t sp)
{
    using namespace mesh_policy;
    const uint32_t mat = material_lookup::material<M>(ctx, proxy, sp);
    bool own, sides = false, known = false;
    if (__builtin_expect(M::r32(mat) == kMaterialVtable, 1)) {
        const uint32_t owner = M::r32(mat + kOwner);
        const bool fixed = M::r32(mat + 0xA0) != 0;
        const uint32_t byte = fixed ? 0 : M::r8(owner + 0x3CC), blend = fixed ? M::r32(mat + 0x9C) : byte;
        bool tl = false;
        if (translucent(blend)) {
            tl = translucent(M::r8(owner + 0x3CC)) && (M::r32(owner + 0x624) >> 17 & 1);
            if (!tl) return 0;
        }
        const bool holes = fixed && M::r32(mat + 0x9C) == 1 ? M::r32(mat + 0xA4) != 0 : M::r32(owner + 0x628) >> 16 & 1;
        own = holes;
        if (!own) own = sides = M::r32(owner + 0x624) >> 28 & 1, known = own;
        if (!own) own = translucent(M::r8(owner + 0x3CC)) && (M::r32(owner + 0x624) >> 17 & 1);
        if (!own) own = (M::r32(mat + 0x94) >> 27 & 1) || M::r8(owner + 0x3CE);
        if (own) {
            two_sided = known ? sides : M::r32(owner + 0x624) >> 28 & 1;
            return proxy;
        }
    } else {
        if (translucent(vcall<M>(ctx, mat, 0xEC)) && !vcall<M>(ctx, mat, 0xE4)) return 0;
        own = vcall<M>(ctx, mat, 0xCC) || vcall<M>(ctx, mat, 0x20) || vcall<M>(ctx, mat, 0xE4);
        if (!own) {
            ctx->gpr[3] = mat;
            D3_CALL(M, ctx, 001829CC);
            own = (uint32_t)ctx->gpr[3] != 0;
        }
    }
    if (!own) proxy = material_lookup::proxy_of<M>(ctx, M::r32(M::r32(material_lookup::kEngine) + 0xE8), 0, 0, sp);
    const uint32_t used = material_lookup::material<M>(ctx, proxy, sp);
    two_sided = M::r32(used) == kMaterialVtable ? M::r32(M::r32(used + kOwner) + 0x624) >> 28 & 1 : vcall<M>(ctx, used, 0x20) != 0;
    return proxy;
}
}  // namespace

template <class M> void d3_AddSubject(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], info = (uint32_t)ctx->gpr[4], views = (uint32_t)ctx->gpr[5];
    {
        const uint32_t first = M::r32(self + 0x524), end = first + (M::r32(self + 0x528) << 2);
        for (uint32_t p = first; p < end; p += 4)
            if (M::r32(p) == info) return;
    }
    const uint32_t flags = M::r32(self + 0x4E0);
    if (!(flags >> 23 & 1)) {
        const bool on = (M::r32(info + 0x34) >> 29 & 1) && !(flags >> 25 & 3);
        M::w32(self + 0x4E0, flags | (uint32_t)on << 23);
    } else M::w32(self + 0x4E0, flags);
    const int32_t n = (int32_t)M::r32(info + 0x14);
    bool meshes = false;
    if (n > 0) {
        const uint32_t only = M::r32(self + 0x58), index = M::r32(info + 0x1C);
        for (int32_t v = 0; v < (int32_t)M::r32(views + 4); v++) {
            const uint32_t view = M::r32(views) + v * 4256;
            if (only && only != view) continue;
            if (M::r32(bit_word<M>(view + 0x538, view + 0x528, index)) >> (index & 31) & 1) {
                if (!(M::r32(M::r32(view + 0x560) + index * 4) >> 31)) continue;
            }
            // Was a mesh of it chosen already?
            const uint32_t list = M::r32(info + 0x10), bits = M::r32(view + 0x5D0), wanted = bits ? bits : view + 0x5C0;
            bool found = false;
            for (int32_t i = 0; i < n && !found; i++) {
                const uint32_t mesh = M::r32(list + i * 4), k = M::r32(mesh + 0x114);
                found = (M::r32(wanted + (uint32_t)((int32_t)k / 32) * 4) >> (k & 31) & 1) && (M::r32(mesh + 0xD8) >> 28 & 1);
            }
            if (found) {
                meshes = true;
                continue;
            }
            const float scale = d3_rf<M>(view + 0x4F0), far2 = distance2<M>(info, view) * (scale * scale);
            const int32_t count = (int32_t)M::r32(info + 0x14);
            for (int32_t i = 0; i < count; i++) {
                const uint32_t mesh = M::r32(list + i * 4);
                const float near_at = d3_rf<M>(mesh + 0x104), all = d3_rf<M>(0x01A12D90), all2 = all * all;
                const float begin = near_at * (M::r8(mesh + 0xFC) ? all2 : d3_rf<M>(0x00089B94)), until = d3_rf<M>(mesh + 0x108) * all2;
                if (!(M::r32(mesh + 0xD8) >> 28 & 1) || begin > far2 || !(until > far2)) continue;
                meshes = true;
                const uint32_t k = M::r32(mesh + 0x114), word = wanted + (uint32_t)((int32_t)k / 32) * 4;
                M::w32(word, M::r32(word) | 1u << (k & 31));
            }
        }
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x140;
    ctx->gpr[1] = frame;
    if (!meshes) {
        shadows::push<M>(ctx, self + 0x518, info);
        ctx->gpr[1] = sp;
        return;
    }
    for (int32_t i = 0; i < (int32_t)M::r32(info + 0x14); i++) {
        const uint32_t mesh = M::r32(M::r32(info + 0x10) + i * 4);
        if (!(M::r32(mesh + 0xD8) >> 28 & 1)) continue;
        bool two_sided = false;
        const uint32_t proxy = drawn_with<M>(ctx, M::r32(mesh + 0xF4), two_sided, frame);
        if (!proxy) continue;
        if (!two_sided) two_sided = M::r32(M::r32(mesh + 0x10C) + 0x34) >> 24 & 1;
        const uint32_t k = M::r32(self + 0x534);
        M::w32(self + 0x534, k + 1);
        if ((int32_t)(k + 1) > (int32_t)M::r32(self + 0x538)) {
            uint32_t data = M::r32(self + 0x530);
            int32_t max = (int32_t)M::r32(self + 0x538);
            shadows::resize<M>(ctx, data, max, shadows::slack((int32_t)(k + 1), max, 12), (int32_t)k, 12, 8);
            M::w32(self + 0x538, (uint32_t)max);
            if (max) M::w32(self + 0x530, data);
        }
        const uint32_t at = M::r32(self + 0x530) + k * 12;
        if (!at) continue;
        M::w32(at, proxy);
        M::w32(at + 4, mesh);
        M::w32(at + 8, two_sided);
    }
    ctx->gpr[1] = sp;
}
template void d3_AddSubject<MemDirect>(ppu_context*);
template void d3_AddSubject<MemOverlay>(ppu_context*);
