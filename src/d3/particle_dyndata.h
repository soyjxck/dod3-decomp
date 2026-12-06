// A particle system's data for the render thread, made new every frame (Unreal Engine 3's FParticleDynamicData):
//   00721BC8  the components that are waiting (the set at 01A24DC0)
//   00783ABC  UParticleSystemComponent::UpdateDynamicData
//   00782E28  UParticleSystemComponent::CreateDynamicData: one block for each emitter
//   00729F18  GetDynamicData of sprite emitters, 0072A858 SubUV, 0072C558 meshes
//   00729584  IsDynamicDataRequired
//   00729964  FillReplayData of the base class (the particles and their order are copied), 0072A588, 0072AD50, 0072CA68
//   0070A8B0, 0070A4D0, 00709FB0  a mesh emitter's data
// Everything is allocated, stored and called in the original's order and at its stack depths. A vtable slot with anything
// else in it gets the call through the pointer.
#pragma once
#include "d3/material_lookup.h"
#include "d3/particle.h"
#include "d3/vec3_exact.h"
#include "d3/locked_malloc.h"

namespace w3ad {

inline uint32_t bit(uint32_t v, int n) { return v >> n & 1; }
template <class M> inline uint32_t slot_code(uint32_t object, uint32_t slot) { return M::r32(M::r32(M::r32(object) + slot)); }

// r1 lowered for as long as this lives
struct Frame {
    ppu_context* c;
    uint64_t sp;
    Frame(ppu_context* ctx, uint32_t size) : c(ctx), sp(ctx->gpr[1]) { ctx->gpr[1] = sp - size; }
    ~Frame() { c->gpr[1] = sp; }
};

// ---- the allocator (000107DC, 0001028C), r1 as their caller has it --------------------------------------------------
template <class M> inline uint32_t app_malloc(ppu_context* ctx, uint32_t size)
{
    const uint32_t g = M::r32(d3mem::kGMalloc);
    if (__builtin_expect(g && d3mem::slot<M>(g, 8) == d3mem::kMallocCode, 1)) {
        Frame f(ctx, 0x80);
        d3mem::locked_malloc<M>(ctx, g, size, 8);
    } else {
        ctx->gpr[3] = size;
        ctx->gpr[4] = 8;
        D3_CALL(M, ctx, 000107DC);
    }
    return (uint32_t)ctx->gpr[3];
}
template <class M> inline uint32_t app_realloc(ppu_context* ctx, uint32_t mem, uint32_t size)
{
    const uint32_t g = M::r32(d3mem::kGMalloc);
    if (__builtin_expect(g && d3mem::slot<M>(g, 0xC) == d3mem::kReallocCode, 1)) {
        Frame f(ctx, 0x90);
        d3mem::locked_realloc<M>(ctx, g, mem, size, 8);
    } else {
        ctx->gpr[3] = mem;
        ctx->gpr[4] = size;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
    }
    return (uint32_t)ctx->gpr[3];
}

// DefaultCalculateSlack (00010390): room for num elements of `size` bytes, when there is room for max
inline int32_t slack(int32_t num, int32_t max, int32_t size)
{
    if (num < max) {
        const uint32_t unused = (uint32_t)max - (uint32_t)num;
        const bool many = unused * (uint32_t)size >= 0x4000u;
        const bool third = 3 * (int64_t)num < 2 * (int64_t)max;
        if ((many || third) && (unused > 0x40 || num == 0)) return num;
        return max;
    }
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int64_t room = (int32_t)((uint32_t)num + (uint32_t)((int32_t)((uint32_t)num * 3) / 8) + 16);
    return num > room ? 0x7FFFFFFF : (int32_t)room;
}

// TArray { data, num, max } at `a`: one more element; its index
template <class M> inline uint32_t add_one(ppu_context* ctx, uint32_t a, uint32_t size)
{
    const uint32_t n = M::r32(a + 4), max = M::r32(a + 8);
    M::w32(a + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)max) {
        const uint32_t room = (uint32_t)slack((int32_t)(n + 1), (int32_t)max, (int32_t)size), data = M::r32(a);
        M::w32(a + 8, room);
        if (data | room) M::w32(a, app_realloc<M>(ctx, data, room * size));
    }
    return n;
}
// TArray::Empty(want): no elements, room for `want`
template <class M> inline void empty(ppu_context* ctx, uint32_t a, uint32_t want, uint32_t size)
{
    const uint32_t max = M::r32(a + 8);
    M::w32(a + 4, 0);
    if (max == want) return;
    const uint32_t data = M::r32(a);
    M::w32(a + 8, want);
    if (data | want) M::w32(a, app_realloc<M>(ctx, data, want * size));
}

// AActor::IsSelected of the component's owner (002CDD10)
template <class M> inline uint32_t selected(ppu_context* ctx, uint32_t comp)
{
    const uint32_t owner = M::r32(comp + 0x4C);
    if (!owner) return 0;
    const uint32_t code = slot_code<M>(owner, 0xD8);
    if (code == 0x000CC6EC) return bit(M::r32(owner + 0xC), 6);
    Frame f(ctx, 0x80);
    ctx->gpr[3] = owner;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3] != 0;
}

// the same bits from one place to another
template <class M, uint32_t N> inline void copy(uint32_t to, uint32_t from)
{
    uint8_t b[N];
    M::rd(from, b, N);
    M::wr(to, b, N);
}

// three floats, each times two others: as fmuls, one after the other
template <class M> inline void scale3(uint32_t to, const float (&v)[3])
{
    for (int i = 0; i < 3; i++) d3_wf<M>(to + 4 * i, v[i]);
}

// ---- FillReplayData ------------------------------------------------------------------------------------------------
// the component's size and its owner's, into out + 0x30
template <class M> inline void owner_scale(uint32_t owner, uint32_t out, float (&s)[3])
{
    const float d = d3_rf<M>(owner + 0x6C);
    const float x = d3_rf<M>(owner + 0x70), y = d3_rf<M>(owner + 0x74), z = d3_rf<M>(owner + 0x78);
    s[0] = s[0] * (x * d);
    s[1] = s[1] * (y * d);
    s[2] = s[2] * (z * d);
    scale3<M>(out + 0x30, s);
}

// 00729964, r1 as its caller has it. `out` is new memory that nobody else knows.
template <class M> inline bool base_replay(ppu_context* ctx, uint32_t inst, uint32_t out)
{
    if (!M::r32(inst + kInstTemplate)) return false;
    const uint32_t active = M::r32(inst + kInstCount);
    if ((int32_t)active <= 0) return false;
    const uint32_t lod = M::r32(inst + kInstLod);
    if (!lod || !bit(M::r32(lod + 0x40), 31)) return false;
    Frame frame(ctx, 0xC0);
    const uint32_t stride = M::r32(inst + kInstStride);
    M::w32(out + 4, 0);
    M::w32(out + 8, active);
    M::w32(out + 0xC, stride);
    for (int i = 0; i < 3; i++) M::w32(out + 0x30 + 4 * i, 0x3F800000);
    M::w32(out + 0x3C, M::r32(inst + 0x3C));
    if (const uint32_t comp = M::r32(inst + kInstComponent)) {
        const float d = d3_rf<M>(comp + 0x1B8);
        float s[3] = { d3_rf<M>(comp + 0x1BC), d3_rf<M>(comp + 0x1C0), d3_rf<M>(comp + 0x1C4) };
        s[0] = s[0] * d;
        s[1] = s[1] * d;
        s[2] = s[2] * d;
        scale3<M>(out + 0x30, s);
        const uint32_t owner = M::r32(comp + 0x4C);
        if (owner && !bit(M::r32(comp + 0x12C), 6)) owner_scale<M>(owner, out, s);
    }
    // the particles
    uint32_t want = M::r32(inst + 0xD8);
    const uint32_t bytes = want * stride, order = want * 2;
    uint32_t num = 0, max = M::r32(out + 0x18);
    if (max != bytes) {
        const uint32_t data = M::r32(out + 0x10);
        M::w32(out + 0x18, bytes);
        max = bytes;
        if (data | bytes) {
            M::w32(out + 0x14, 0);
            M::w32(out + 0x10, app_realloc<M>(ctx, data, bytes));
            num = M::r32(out + 0x14);
            max = M::r32(out + 0x18);
        }
    }
    num += bytes;
    M::w32(out + 0x14, num);
    if ((int32_t)num > (int32_t)max) {
        const uint32_t room = (uint32_t)slack((int32_t)num, (int32_t)max, 1), data = M::r32(out + 0x10);
        M::w32(out + 0x18, room);
        if (data | room) M::w32(out + 0x10, app_realloc<M>(ctx, data, room));
    }
    if (bytes) M::move(M::r32(out + 0x10), M::r32(inst + kInstData), bytes);
    // their order
    want = M::r32(inst + 0xD8);
    uint32_t to = M::r32(out + 0x1C);
    max = M::r32(out + 0x24);
    num = 0;
    if (max != want) {
        M::w32(out + 0x24, want);
        max = want;
        if (to | want) {
            M::w32(out + 0x20, 0);
            to = app_realloc<M>(ctx, to, want * 2);
            want = M::r32(inst + 0xD8);
            num = M::r32(out + 0x20);
            max = M::r32(out + 0x24);
            M::w32(out + 0x1C, to);
        }
    }
    num += want;
    M::w32(out + 0x20, num);
    if ((int32_t)num > (int32_t)max) {
        const uint32_t room = (uint32_t)slack((int32_t)num, (int32_t)max, 2);
        to = M::r32(out + 0x1C);
        M::w32(out + 0x24, room);
        if (to | room) {
            to = app_realloc<M>(ctx, to, room * 2);
            M::w32(out + 0x1C, to);
        }
    }
    if (order) M::move(to, M::r32(inst + kInstIndices), order);
    // the rest of it
    M::w32(out + 0x9C, 0);
    const uint32_t req = M::r32(lod + 0x44), tmpl = M::r32(inst + kInstTemplate);
    const uint32_t flags = M::r32(req + 0x50);
    M::w32(out + 0x40, bit(flags, 18));
    copy<M, 4>(out + 0x44, req + 0xAC);
    copy<M, 12>(out + 0x48, req + 0xA0);
    M::w8(out + 0x54, M::r8(req + 0x48));
    M::w32(out + 0x58, bit(flags, 29));
    M::w32(out + 0x5C, bit(flags, 31));
    M::w32(out + 0x60, bit(flags, 30));
    M::w32(out + 0x64, 0);
    M::w32(out + 0x6C, bit(flags, 17) ? M::r32(req + 0xB0) : 0xFFFFFFFFu);
    M::w32(out + 0x70, M::r8(tmpl + 0x48));
    M::w32(out + 0x78, M::r32(inst + 0x20));
    M::w32(out + 0x7C, M::r32(inst + kInstDynParamOff));
    if (const uint32_t lock = M::r32(inst + 0x124))
        if (bit(M::r32(lock + 0x3C), 25)) {
            const uint8_t axis = M::r8(lock + 0x44);
            M::w8(out + 0x68, axis);
            if (axis) M::w32(out + 0x64, 1);
        }
    const uint32_t orbits = M::r32(lod + kLodOrbitModules + 4);
    if ((int32_t)orbits > 0) {
        const uint32_t base = M::r32(M::r32(tmpl + 0x4C));
        const uint32_t key = M::r32(M::r32(base + kLodOrbitModules) + (orbits - 1) * 4);
        M::w32(out + 0x74, M::r32(d3p_map_find<M>(inst, key)));
    }
    M::w8(out + 0x80, M::r8(req + 0x4C));
    copy<M, 24>(out + 0x84, req + 0xB8);
    return true;
}

// ---- materials ------------------------------------------------------------------------------------------------------
inline bool is_instance(uint32_t vt)
{
    return vt == material_lookup::kInstanceConstant || vt == material_lookup::kInstanceTimeVarying || vt == material_lookup::kInstance;
}
inline bool is_material(uint32_t vt) { return vt == material_lookup::kMaterial || vt == material_lookup::kDecalMaterial; }

// 001FFC64 for usage 2 (sprites) and 4 (SubUV)
template <class M> inline bool usage_set(uint32_t mat, uint32_t usage)
{
    if (bit(M::r32(mat + 0x628), 31)) return false;
    const uint32_t f = M::r32(mat + 0x624);
    if (bit(f, 15)) return false;
    return bit(f, usage == 2 ? 8 : 6) || bit(f, 14);
}

// The emitter's material, if it can be used for `usage` (2 or 4; slot 0x188); else the engine's default one. A chain of
// instances is walked up to its material (002082E8, 00207AD0); the marks the original sets on the way are gone again when
// it is done.
template <class M> inline uint32_t usable_material(ppu_context* ctx, uint32_t mat, uint32_t usage)
{
    const uint32_t standard = 0x01999164;
    if (mat) {
        uint32_t m = mat, vt = M::r32(m);
        int known = -1;
        for (int i = 0; i < 8 && known < 0; i++) {
            if (is_material(vt)) {
                if (i && !material_lookup::resource<M>(m)) break;       // (00200160: the default material then)
                known = usage_set<M>(m, usage);
            }
            else if (is_instance(vt)) {
                if (bit(M::r32(m + 0x1E4), 29)) break;
                m = M::r32(m + 0x1D0);
                if (!m) break;
                vt = M::r32(m);
            } else break;
        }
        if (known > 0) return mat;
        if (known < 0) {
            const uint32_t code = slot_code<M>(mat, 0x188);
            ctx->gpr[3] = mat;
            ctx->gpr[4] = usage;
            ctx->gpr[5] = 0;
            d3_icall<M>(ctx, code);
            if ((uint32_t)ctx->gpr[3]) return mat;
        }
    }
    return M::r32(M::r32(standard) + 0xE8);
}

// slot 0x190 (material, 2): the resource in use. `plain`: nothing was called for it.
template <class M> inline uint32_t material_resource(ppu_context* ctx, uint32_t mat, bool& plain)
{
    uint32_t m = mat;
    plain = true;
    for (int i = 0; i < 8; i++) {
        const uint32_t vt = M::r32(m);
        if (is_material(vt)) return material_lookup::resource<M>(m);
        if (!is_instance(vt) || bit(M::r32(m + 0x1E4), 31)) break;
        m = M::r32(m + 0x1D0);
        if (!m) return 0;
    }
    plain = false;
    const uint32_t code = slot_code<M>(mat, 0x190);
    ctx->gpr[3] = mat;
    ctx->gpr[4] = 2;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}

// 0072A588
template <class M> inline bool sprite_replay(ppu_context* ctx, uint32_t inst, uint32_t out)
{
    if ((int32_t)M::r32(inst + kInstCount) <= 0) return false;
    Frame f(ctx, 0x80);
    if (!base_replay<M>(ctx, inst, out)) return false;
    M::w32(out + 4, 1);
    M::w32(out + 0x9C, usable_material<M>(ctx, M::r32(inst + 0x144), 2));
    return true;
}

// 0072AD50
template <class M> inline bool subuv_replay(ppu_context* ctx, uint32_t inst, uint32_t out)
{
    Frame f(ctx, 0x90);
    if (!base_replay<M>(ctx, inst, out)) return false;
    const uint32_t lod = M::r32(inst + kInstLod);
    if (!lod || !bit(M::r32(lod + 0x40), 31)) return false;
    M::w32(out + 4, 2);
    M::w32(out + 0x9C, usable_material<M>(ctx, M::r32(inst + 0x144), 4));
    M::w32(out + 0xA0, M::r32(inst + 0x1C));
    const uint32_t req = M::r32(lod + 0x44);
    M::w32(out + 0xA4, M::r32(req + 0x90));
    M::w32(out + 0xA8, M::r32(req + 0x94));
    M::w32(out + 0xAC, bit(M::r32(req + 0x50), 19));
    return true;
}

// 0072CA68
template <class M> inline bool mesh_replay(ppu_context* ctx, uint32_t inst, uint32_t out)
{
    Frame f(ctx, 0x80);
    if (!base_replay<M>(ctx, inst, out)) return false;
    const uint32_t lod = M::r32(inst + kInstLod);
    if (!lod || !bit(M::r32(lod + 0x40), 31)) return false;
    const uint32_t req = M::r32(lod + 0x44);
    M::w32(out + 4, 3);
    M::w32(inst + 0x144, M::r32(req + 0x44));
    M::w32(out + 0x9C, 0);
    const uint32_t flags = M::r32(req + 0x50);
    M::w32(out + 0xB0, bit(flags, 20));
    M::w32(out + 0xA0, M::r8(req + 0x4B));
    M::w32(out + 0xA4, M::r32(inst + 0x1C));
    M::w32(out + 0xA8, M::r32(req + 0x90));
    M::w32(out + 0xAC, M::r32(req + 0x94));
    M::w32(out + 0xB4, M::r32(inst + 0x154));
    M::w32(out + 0xBC, M::r32(inst + 0x150));
    const uint32_t mesh = M::r32(inst + 0x148);
    M::w8(out + 0xB8, M::r8(mesh + 0x4C));
    const float one = d3_rf<M>(0x0008C3F0);
    float s[3] = { one, one, one };
    for (int i = 0; i < 3; i++) M::w32(out + 0x30 + 4 * i, 0x3F800000);
    const uint32_t comp = M::r32(inst + kInstComponent);
    if (comp && !bit(flags, 29)) {
        if (!M::r32(inst + 0x158)) {
            const float d = d3_rf<M>(comp + 0x1B8);
            s[0] = d3_rf<M>(comp + 0x1BC) * d;
            s[1] = d3_rf<M>(comp + 0x1C0) * d;
            s[2] = d3_rf<M>(comp + 0x1C4) * d;
            scale3<M>(out + 0x30, s);
        }
        const uint32_t owner = M::r32(comp + 0x4C);
        if (owner && !bit(M::r32(comp + 0x12C), 6)) owner_scale<M>(owner, out, s);
    }
    if (M::r8(mesh + 0x4D)) return true;
    const uint32_t lock = M::r32(inst + 0x124);
    if (!lock || !bit(M::r32(lock + 0x3C), 25)) return true;
    const uint8_t axis = M::r8(lock + 0x44);
    M::w8(out + 0x68, axis);
    if (!axis) return true;
    M::w32(out + 0x64, 1);
    const uint32_t plus = 0x3F800000, minus = 0xBF800000;
    uint32_t v[3] = { 0, 0, plus };
    if (axis == 6) v[2] = minus;
    else if (axis == 5) v[1] = minus, v[2] = 0;
    else if (axis == 4) v[0] = minus, v[2] = 0;
    else if (axis == 2) v[1] = plus, v[2] = 0;
    else if (axis == 1) v[0] = plus, v[2] = 0;
    for (int i = 0; i < 3; i++) M::w32(out + 0xC0 + 4 * i, v[i]);
    return true;
}

// slot 0xD8; r1 as its caller has it
template <class M> inline bool fill_replay(ppu_context* ctx, uint32_t inst, uint32_t out)
{
    const uint32_t code = slot_code<M>(inst, 0xD8);
    if (code == 0x0072A588) return sprite_replay<M>(ctx, inst, out);
    if (code == 0x0072AD50) return subuv_replay<M>(ctx, inst, out);
    if (code == 0x0072CA68) return mesh_replay<M>(ctx, inst, out);
    ctx->gpr[3] = inst;
    ctx->gpr[4] = out;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3] != 0;
}

// ---- GetDynamicData ------------------------------------------------------------------------------------------------
// 00729584
template <class M> inline bool required(uint32_t inst, uint32_t lod)
{
    const uint32_t count = M::r32(inst + kInstCount), comp = M::r32(inst + kInstComponent);
    if ((int32_t)count <= 0) return false;
    const uint32_t tmpl = M::r32(inst + kInstTemplate);
    if (tmpl && M::r8(tmpl + 0x48) == 3) return false;
    if (!lod || !bit(M::r32(lod + 0x40), 31)) return false;
    const uint32_t req = M::r32(lod + 0x44);
    if (bit(M::r32(req + 0x50), 17) && !M::r32(req + 0xB0)) return false;
    return comp != 0;
}
template <class M> inline bool is_required(ppu_context* ctx, uint32_t inst, uint32_t lod)
{
    const uint32_t code = slot_code<M>(inst, 0xA4);
    if (code == 0x00729584) return required<M>(inst, lod);
    ctx->gpr[3] = inst;
    ctx->gpr[4] = lod;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3] != 0;
}

// delete: the destructor that frees (slot 4)
template <class M> inline void destroy(ppu_context* ctx, uint32_t p)
{
    if (!p) return;
    const uint32_t code = slot_code<M>(p, 4);
    ctx->gpr[3] = p;
    d3_icall<M>(ctx, code);
}

// 00729F18 (sprites) and 0072A858 (SubUV: `subuv`), r1 as their caller has it
template <class M> inline uint32_t sprite_data(ppu_context* ctx, uint32_t inst, uint64_t sel, bool subuv)
{
    Frame frame(ctx, 0xA0);
    const uint32_t lod = M::r32(inst + kInstLod);
    if (!is_required<M>(ctx, inst, lod)) return 0;
    const uint32_t p = app_malloc<M>(ctx, subuv ? 308 : 292);
    if (p) {
        M::w32(p, subuv ? 0x016D0228 : 0x016D01C8);
        M::w32(p + 4, M::r32(p + 4) & 0x7FFFFFFF);
        copy<M, 4>(p + 8, M::r32(lod + 0x44) + 0xB4);
        M::fill(p + 0xC, 0, 0xC);
        M::fill(p + 0x58, 0, 0x14);
        M::w32(p + 0x6C, M::r32(p + 0x6C) & 0x7FFFFFFF);
        M::w32(p + 0x7C, 0);
        M::w32(p + 0x80, subuv ? 0x016D0218 : 0x016D01B8);
        M::fill(p + 0x84, 0, 0x2C);
        for (int i = 0; i < 3; i++) M::w32(p + 0xB0 + 4 * i, 0x3F800000);
        M::fill(p + 0xBC, 0, 0x19);
        M::w64(p + 0xD8, 0);
        M::w64(p + 0xE0, 1ull << 32);
        M::w8(p + 0xE8, 0);
        M::fill(p + 0xEC, 0, 0x15);
        M::fill(p + 0x11C, 0, subuv ? 0x18 : 8);
    }
    if (!fill_replay<M>(ctx, inst, p + 0x80)) {
        destroy<M>(ctx, p);
        return 0;
    }
    M::w32(p + 4, (M::r32(p + 4) & 0x7FFFFFFF) | (uint32_t)sel << 31);
    const uint32_t mat = M::r32(p + 0x11C);
    M::w32(p + 0x6C, M::r32(p + 0x6C) & 0x7FFFFFFF);
    bool plain;
    uint32_t res = material_resource<M>(ctx, mat, plain);
    if (res) {
        if (!plain) res = material_resource<M>(ctx, M::r32(p + 0x11C), plain);
        M::w32(p + 0x6C, (M::r32(p + 0x6C) & 0x7FFFFFFF) | bit(M::r32(res + 0x94), 29) << 31);
    }
    const uint32_t proxy = material_lookup::proxy_of<M>(ctx, M::r32(p + 0x11C), 0, 0, ctx->gpr[1]);
    M::w32(p + 0x64, proxy);
    M::w32(p + 0x68, proxy);
    M::w32(p + 0x11C, 0);
    return p;
}

// ---- a mesh emitter's data ------------------------------------------------------------------------------------------
enum : uint32_t {
    kMeshTypeClass = 0x0199C0C8,        // UParticleModuleTypeDataMesh's class, 0 until it is made
    kMeshPhysXClass = 0x0199C0D0,       // UParticleModuleTypeDataMeshPhysX's
    kAxisNumbers = 0x0070A898,          // doubles 0, 1, -1
};
template <class M> inline bool is_a(uint32_t object, uint32_t cls)
{
    for (uint32_t c = M::r32(object + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) return true;
    return false;
}

// 00709FB0, r1 as its caller has it
template <class M> inline void make_mesh_data(ppu_context* ctx, uint32_t p, uint32_t req)
{
    M::w32(p, 0x016D0328);
    M::w32(p + 4, M::r32(p + 4) & 0x7FFFFFFF);
    copy<M, 4>(p + 8, req + 0xB4);
    M::fill(p + 0xC, 0, 0xC);
    M::fill(p + 0x58, 0, 0x14);
    M::w32(p + 0x6C, M::r32(p + 0x6C) & 0x7FFFFFFF);
    M::w32(p + 0x7C, 0x016D02A4);
    M::fill(p + 0x80, 0, 0x2C);
    for (int i = 0; i < 3; i++) M::w32(p + 0xAC + 4 * i, 0x3F800000);
    M::fill(p + 0xB8, 0, 0x19);
    M::w64(p + 0xD4, 0);
    M::w64(p + 0xDC, 1ull << 32);
    M::w8(p + 0xE4, 0);
    M::fill(p + 0xE8, 0, 0x15);
    M::fill(p + 0x118, 0, 0x1D);
    M::w32(p + 0x138, 0);
    M::w32(p + 0x13C, 0x3F800000);
    M::w64(p + 0x140, 0);
    M::w32(p + 0x148, 0xFFFFFFFFu);
    M::fill(p + 0x14C, 0, 0x1C);
    M::w32(p + 0x168, (M::r32(p + 0x168) & 0x7FFFFFFF) | 0x40000000);
    M::fill(p + 0x16C, 0, 0x1C);
    M::w32(p + 0x188, 0xFFFFFFFFu);
    M::w32(p + 0x18C, 0);
    M::w32(p + 0x190, M::r32(p + 0x190) & 0x7FFFFFFF);
    M::fill(p + 0x194, 0, 0xC);
    M::w32(p + 0x1A0, M::r32(p + 0x1A0) & 0x1F00FFFF);
    if (!M::r32(0x01999164)) return;
    // 002A3F58, 005E54E8: the world of the engine's first player
    const uint32_t info = M::r32(M::r32(M::r32(M::r32(0x0199B880) + 0x50) + 0x3C));
    if (!info) return;
    const uint32_t flags = M::r32(info + 0x330);
    if ((bit(flags, 22) || bit(flags, 21)) && M::r32(0x01A12DC4)) M::w32(p + 0x168, M::r32(p + 0x168) & ~0x40000000u);
}

// 0070A4D0, r1 as its caller has it: the materials of a mesh's parts, into the array at `out`, and each once into the
// component's list. False, before anything is written: a class it needs is not there yet.
template <class M> inline bool mesh_materials(ppu_context* ctx, uint32_t out, uint32_t mesh, uint32_t inst, int64_t lod_at)
{
    const uint32_t lod = M::r32(M::r32(M::r32(mesh + 0x1EC) + 0x3C) + (uint32_t)lod_at * 4);
    const uint32_t parts = M::r32(lod + 0xE8);
    // the first part without a material of its own: what stands for it
    uint32_t stand_in = 0;
    for (uint32_t i = 0; (int32_t)i < (int32_t)parts; i++) {
        if ((int32_t)i < (int32_t)M::r32(inst + 0x160) && M::r32(M::r32(inst + 0x15C) + i * 4)) continue;
        const uint32_t tmpl = M::r32(inst + kInstTemplate), at = M::r32(inst + 0xC);
        if ((int32_t)at >= (int32_t)M::r32(tmpl + 0x50)) break;
        const uint32_t l = M::r32(M::r32(tmpl + 0x4C) + at * 4);
        if (!l) break;
        const uint32_t type = M::r32(l + 0x54);
        if (!type) break;
        const uint32_t cls = M::r32(kMeshTypeClass);
        if (!cls) return false;
        if (is_a<M>(type, cls) && bit(M::r32(type + 0x48), 28)) stand_in = M::r32(M::r32(l + 0x44) + 0x44);
        break;
    }
    Frame f(ctx, 0x100);
    empty<M>(ctx, out, parts, 4);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(lod + 0xE8); i++) {
        uint32_t mat = 0;
        if ((int32_t)i < (int32_t)M::r32(inst + 0x160)) mat = M::r32(M::r32(inst + 0x15C) + i * 4);
        if (!mat) mat = stand_in;
        if (!mat && (int32_t)i < (int32_t)M::r32(mesh + 0x1DC)) mat = M::r32(M::r32(mesh + 0x1D8) + i * 4);
        if (!mat) mat = M::r32(M::r32(0x01999164) + 0xE8);
        const uint32_t list = M::r32(inst + kInstComponent) + 0x200;
        const uint32_t n = M::r32(list + 4);
        uint32_t k = 0;
        while ((int32_t)k < (int32_t)n && M::r32(M::r32(list) + k * 4) != mat) k++;
        if ((int32_t)k >= (int32_t)n) {
            const uint32_t at = add_one<M>(ctx, list, 4);
            const uint32_t to = M::r32(list) + at * 4;
            if (to) M::w32(to, mat);
        }
        const uint32_t at = add_one<M>(ctx, out, 4);
        const uint32_t to = M::r32(out) + at * 4;
        if (to) M::w32(to, mat);
    }
    return true;
}

// 0070A8B0, r1 as its caller has it
template <class M> inline void fill_mesh_data(ppu_context* ctx, uint32_t p, uint64_t sel, uint32_t inst, uint32_t static_mesh, uint32_t mesh)
{
    Frame f(ctx, 0x80);
    M::w32(p + 0x14C, static_mesh);
    M::w32(p + 4, (M::r32(p + 4) & 0x7FFFFFFF) | (uint32_t)sel << 31);
    if (!mesh_materials<M>(ctx, p + 0x150, mesh, inst, 0)) {
        ctx->gpr[3] = p + 0x150;
        ctx->gpr[4] = mesh;
        ctx->gpr[5] = inst;
        ctx->gpr[6] = 0;
        D3_CALL(M, ctx, 0070A4D0);
    }
    if (const uint32_t mod = M::r32(inst + 0x148)) {
        M::w32(p + 0x188, M::r32(inst + 0x14));
        uint32_t flags = M::r32(mod + 0x48);
        M::w32(p + 0x168, (M::r32(p + 0x168) & 0x7FFFFFFF) | bit(flags, 29) << 31);
        const float zero = d3_rf<M>(kAxisNumbers);
        const float a = d3_rf<M>(mod + 0x50), b = d3_rf<M>(mod + 0x54), c = d3_rf<M>(mod + 0x58);
        if (a != zero || b != zero || c != zero) {
            M::w32(p + 0x190, M::r32(p + 0x190) | 0x80000000u);
            copy<M, 4>(p + 0x194, mod + 0x54);
            copy<M, 4>(p + 0x198, mod + 0x50);
            copy<M, 4>(p + 0x19C, mod + 0x58);
        } else M::w32(p + 0x190, M::r32(p + 0x190) & 0x7FFFFFFF);
        if (bit(flags, 27)) {
            const uint32_t way = M::r8(mod + 0x4F);
            uint32_t v = M::r32(p + 0x1A0) | 0x40000000;
            v = (v & ~0x20FF0000u) | way << 16 | bit(flags, 26) << 29;
            M::w32(p + 0x1A0, v);
        }
        const uint32_t axis = M::r8(mod + 0x4D);
        if (axis >= 1 && axis <= 6) {
            M::w32(p + 0x1A0, M::r32(p + 0x1A0) | 0x80000000u);
            for (uint32_t i = 0; i < 3; i++) {
                const uint64_t v = M::r64(kAxisNumbers + (axis == i + 1 ? 8 : axis == i + 4 ? 16 : 0));
                double d;
                memcpy(&d, &v, 8);
                d3_wf<M>(p + 0x13C + 4 * i, (float)d);
            }
        } else {
            const uint32_t way = M::r8(p + 0x1A1);
            if (way >= 5 && way <= 8) {
                M::w32(p + 0x13C, 0x3F800000);
                M::w64(p + 0x140, 0);
                M::w32(p + 0x1A0, M::r32(p + 0x1A0) | 0x80000000u);
            }
        }
        const uint32_t cls = M::r32(kMeshPhysXClass);
        uint32_t physx = 0;
        if (!cls) {
            ctx->gpr[3] = mod;
            D3_CALL(M, ctx, 013562A0);
            physx = (uint32_t)ctx->gpr[3];
        } else if (is_a<M>(mod, cls)) physx = mod;
        if (physx) copy<M, 4>(p + 0x1A4, physx + 0x78);
    }
    M::w32(p + 0x18C, inst);
}

// 0072C558, r1 as its caller has it
template <class M> inline uint32_t mesh_data(ppu_context* ctx, uint32_t inst, uint64_t sel)
{
    Frame frame(ctx, 0xB0);
    const uint32_t lod = M::r32(inst + kInstLod);
    if (!is_required<M>(ctx, inst, lod)) return 0;
    const uint32_t at = M::r32(inst + 0x14C);
    if (at == 0xFFFFFFFFu) return 0;
    const uint32_t comp = M::r32(inst + kInstComponent);
    if ((int32_t)at >= (int32_t)M::r32(comp + 0x1F8)) return 0;
    const uint32_t mesh = M::r32(M::r32(comp + 0x1F4) + at * 4);
    if (!mesh) return 0;
    const uint32_t p = app_malloc<M>(ctx, 424);
    if (p) make_mesh_data<M>(ctx, p, M::r32(lod + 0x44));
    if (!fill_replay<M>(ctx, inst, p + 0x7C)) {
        destroy<M>(ctx, p);
        return 0;
    }
    fill_mesh_data<M>(ctx, p, sel, inst, M::r32(M::r32(inst + 0x148) + 0x44), mesh);
    return p;
}

// slot 0xA8; r1 as its caller has it
template <class M> inline uint32_t dynamic_data(ppu_context* ctx, uint32_t inst, uint64_t sel)
{
    const uint32_t code = slot_code<M>(inst, 0xA8);
    if (code == 0x00729F18) return sprite_data<M>(ctx, inst, sel, false);
    if (code == 0x0072A858) return sprite_data<M>(ctx, inst, sel, true);
    if (code == 0x0072C558) return mesh_data<M>(ctx, inst, sel);
    ctx->gpr[3] = inst;
    ctx->gpr[4] = sel;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}

// ---- the component -------------------------------------------------------------------------------------------------
// is this component's data made the ordinary way? (1: a replay is being recorded, 2: one is being played)
template <class M> inline bool ordinary(uint32_t comp)
{
    const uint8_t s = M::r8(comp + 0x269);
    return s != 1 && s != 2;
}

// 00782E28, r1 as its caller has it, for an ordinary component
template <class M> inline uint32_t create_data(ppu_context* ctx, uint32_t comp)
{
    Frame frame(ctx, 0xE0);
    const uint32_t p = app_malloc<M>(ctx, 44);
    M::w32(p, 0x016D0548);
    M::fill(p + 4, 0, 0x10);
    if (const uint32_t tmpl = M::r32(comp + 0x1D8)) {
        const float x = d3_rf<M>(tmpl + 0xB8), y = d3_rf<M>(tmpl + 0xBC), z = d3_rf<M>(tmpl + 0xC0);
        for (int i = 0; i < 3; i++) {
            float v = y * d3_rf<M>(comp + 0xA0 + 4 * i);
            v = d3v::fma1(x, d3_rf<M>(comp + 0x90 + 4 * i), v);
            v = d3v::fma1(z, d3_rf<M>(comp + 0xB0 + 4 * i), v);
            d3_wf<M>(p + 0x1C + 4 * i, v + d3_rf<M>(comp + 0xC0 + 4 * i));
        }
        copy<M, 4>(p + 0x28, tmpl + 0xC4);
    }
    if (bit(M::r32(comp + 0x224), 15)) return p;
    empty<M>(ctx, p + 4, M::r32(comp + 0x1EC), 4);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
        const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
        if (!inst) continue;
        const uint32_t sel = selected<M>(ctx, comp);
        const uint32_t d = dynamic_data<M>(ctx, inst, sel);
        if (!d) continue;
        M::w32(d + 4, M::r32(d + 4) | 0x40000000);
        const uint32_t at = add_one<M>(ctx, p + 4, 4);
        M::w32(M::r32(p + 4) + at * 4, d);
    }
    return p;
}

// 00783ABC
template <class M> inline void set_data(ppu_context* ctx, uint32_t proxy, uint32_t data)
{
    ctx->gpr[3] = proxy;
    ctx->gpr[4] = data;
    D3_CALL(M, ctx, 0072108C);
}
template <class M> inline void update_data(ppu_context* ctx, uint32_t comp, uint32_t proxy)
{
    if (!proxy) return;
    Frame frame(ctx, 0x80);
    const int32_t n = (int32_t)M::r32(comp + 0x1EC);
    if (n <= 0) return set_data<M>(ctx, proxy, 0);
    const uint32_t list = M::r32(comp + 0x1E8), tmpl = M::r32(comp + 0x1D8);
    uint32_t flags = M::r32(comp + 0x224), alive = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t inst = M::r32(list + (uint32_t)i * 4);
        if (inst && (int32_t)M::r32(inst + kInstCount) > 0) alive++;
    }
    if (!M::r32(0x0199BEA8) && !(d3_rf<M>(comp + 0x28C) <= d3_rf<M>(tmpl + 0x74))) {
        flags |= 0x800;
        M::w32(comp + 0x28C, 0);
        M::w32(comp + 0x224, flags);
    }
    if (!bit(flags, 11) && !alive && !M::r8(comp + 0x269)) return set_data<M>(ctx, proxy, 0);
    uint32_t d;
    if (ordinary<M>(comp)) d = create_data<M>(ctx, comp);
    else {
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 00782E28);
        d = (uint32_t)ctx->gpr[3];
    }
    M::w32(d + 0x10, bit(M::r32(comp + 0x224), 11));
    set_data<M>(ctx, proxy, d);
}

// ---- the set of those that wait --------------------------------------------------------------------------------------
// 00721BC8. A TMap: +4 elements of 16 bytes { component, .. }, +8 how many, +0x10 a word a bit each where there is no
// list at +0x20, +0x24 bits, +0x30 free ones, +0x34 the hash's only bucket where there is no list at +0x38, +0x3C buckets.
template <class M> inline void pending(ppu_context* ctx, uint32_t set)
{
    Frame frame(ctx, 0xD0);
    const uint32_t local = (uint32_t)ctx->gpr[1] + 0x74;        // (where there is neither a list nor a word: a zero)
    auto words = [&]() {
        uint32_t w = M::r32(set + 0x20);
        if (!w) w = set + 0x10;
        return w ? w : local;
    };
    int32_t word = 0, index;
    uint32_t keep = 0xFFFFFFFFu, low = 1;
    // the next bit that is set, from the bits `w` of word `word` on
    auto next = [&](uint32_t w, uint32_t list) {
        while (!w) {
            const int32_t bits = (int32_t)M::r32(set + 0x24);
            if (++word > (bits - 1) / 32) {
                index = bits;
                return;
            }
            keep = 0xFFFFFFFFu;
            w = M::r32(list + (uint32_t)word * 4);
        }
        low = w & (0u - w);
        index = word * 32 + __builtin_ctz(w);
    };
    uint32_t list = words();
    next(M::r32(list), list);
    while (index < (int32_t)M::r32(set + 0x24)) {
        const uint32_t comp = M::r32(M::r32(set + 4) + (uint32_t)index * 16);
        if (comp) {
            const uint32_t info = M::r32(comp + 0x78);
            const uint32_t proxy = info ? M::r32(info + 4) : 0;
            if (proxy) {
                uint32_t flags = M::r32(comp + 0x224);
                if (bit(flags, 12)) {
                    const uint32_t code = slot_code<M>(comp, 0x2F0);
                    ctx->gpr[3] = comp;
                    ctx->gpr[4] = proxy;
                    d3_icall<M>(ctx, code);
                    flags = M::r32(comp + 0x224);
                }
                if (bit(flags, 24)) {
                    const uint32_t code = slot_code<M>(comp, 0x2EC);
                    if (code == 0x00783ABC) update_data<M>(ctx, comp, proxy);
                    else {
                        ctx->gpr[3] = comp;
                        ctx->gpr[4] = proxy;
                        d3_icall<M>(ctx, code);
                    }
                } else if (bit(flags, 28) || bit(flags, 30)) {
                    if (M::r32(comp + 0x78)) set_data<M>(ctx, proxy, 0);
                }
            }
        }
        list = words();
        keep &= ~low;
        next(M::r32(list + (uint32_t)word * 4) & keep, list);
    }
    const uint32_t n = M::r32(set + 8) - M::r32(set + 0x30);
    ctx->gpr[3] = set + 4;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)n;
    D3_CALL(M, ctx, 00F32468);
    ctx->gpr[3] = set + 4;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)n;
    ctx->gpr[5] = 1;
    D3_CALL(M, ctx, 00F32F20);
    if ((uint32_t)ctx->gpr[3]) return;
    int32_t buckets = (int32_t)M::r32(set + 0x3C);
    for (int32_t i = 0; i < buckets; i++) {
        const uint32_t h = M::r32(set + 0x38);
        M::w32((h ? h : set + 0x34) + ((uint32_t)i & (uint32_t)(buckets - 1)) * 4, 0xFFFFFFFFu);
        buckets = (int32_t)M::r32(set + 0x3C);
    }
}

}  // namespace w3ad
