// Actors and their components: bringing the components up to date with the actor's place in the world.
//
// The actor's matrix is made only when a component needs it. The original made it for every actor, and in a fight
// nearly all of the 270 a frame have nothing to bring up to date.
#pragma once
#include "cpu/decomp.h"
#include "d3/v4.h"
#include <math.h>

enum : uint32_t {
    kActorComponents = 0x3C,        // TArray<UActorComponent*>; count at 0x40
    kActorLocation = 0x54,
    kActorRotation = 0x60,
    kActorScale = 0x6C,
    kActorScale3D = 0x70,
    kActorPrePivot = 0x7C,
    kActorFlags = 0xAC,
    kActorCollision = 0x188,        // its CollisionComponent

    kCompClass = 0x34,
    kCompScene = 0x48,
    kCompOwner = 0x4C,
    kCompFlags = 0x50,              // kAttached and the next two
    kCompAlwaysCollide = 0x12C,     // bit 27: kept up to date in collision updates too

    kAttached = 0x80000000u,
    kNeedsReattach = 0x20000000u,
    kNeedsTransform = 0x10000000u,

    kSlotSetParentToWorld = 0x128,
    kSlotAttach = 0x12C,
    kSlotUpdateTransform = 0x130,
    kSlotDetach = 0x134,
    kSlotUpdateChildren = 0x140,
    kSlotIsValid = 0x144,
    kSlotUpdateComponents = 0x330,  // of an actor

    kNothing = 0x00018EF0,          // a function that is only a return
    kGWorld = 0x0199B880,
    kPrimitiveComponentClass = 0x01990DD4,
};

namespace d3ac {

// A NaN as the lifted code makes it.
static inline float fix(float f)
{
    if (__builtin_expect(f != f, 0)) {
        const uint32_t v = 0x7FC00000u;
        memcpy(&f, &v, 4);
    }
    return f;
}
// vmaddfp, vmulfp and vnmsubfp of one lane: one rounding
struct Quick {
    static inline float madd(float a, float c, float b) { return __builtin_fmaf(a, c, b); }
    static inline float nmsub(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }
    static inline float mul(float a, float c) { return a * c; }
};
struct Exact {      // when a NaN came up somewhere
    static inline float madd(float a, float c, float b) { return fix(__builtin_fmaf(a, c, b)); }
    static inline float nmsub(float a, float c, float b)
    {
        const float r = __builtin_fmaf(a, c, -b);
        return r != r ? fix(r) : -r;
    }
    static inline float mul(float a, float c) { return fix(a * c); }
};

static inline float flipped(float f)        // the sign bit only, of a NaN too
{
    uint32_t v;
    memcpy(&v, &f, 4);
    v ^= 0x80000000u;
    memcpy(&f, &v, 4);
    return f;
}
static inline float less(float a, float b)  // vsubfp; b is fixed
{
    float r = a - b;
    if (__builtin_expect(r != r, 0)) {
        uint32_t v;
        if (a != a) {
            memcpy(&v, &a, 4);
            v |= 0x00400000u;
        } else v = 0x7FC00000u;
        memcpy(&r, &v, 4);
    }
    return r;
}

// The matrix of location, rotation, scale and pre-pivot. The steps and their order are the executable's.
template <class F>
static inline void matrix(float* m, const float* loc, float S, const float* s3, const float* p, float SP, float SY, float SR, float CP, float CY,
                          float CR, float one)
{
    const float sx = F::mul(s3[0], S), sy = F::mul(s3[1], S), sz = F::mul(s3[2], S);
    const float crsy = F::mul(CR, SY), crcy = F::mul(CR, CY), cysp = F::mul(CY, SP), srsy = F::mul(SR, SY);
    const float cpsx = F::mul(CP, sx), cpsy = F::mul(CP, sy);
    const float t6 = F::mul(F::mul(CP, CY), sx);
    const float t24 = F::mul(F::mul(CP, CR), sz);
    const float t25 = F::mul(cpsx, SY);
    const float t23 = F::madd(F::mul(SP, SR), SY, crcy);
    const float t28 = flipped(F::nmsub(cysp, SR, crsy));
    const float t29 = F::mul(F::mul(CR, SP), SY);
    const float t30 = F::madd(crcy, SP, srsy);
    const float t44 = flipped(F::nmsub(CY, SR, t29));
    m[0] = t6;
    m[1] = t25;
    m[2] = F::mul(sx, SP);
    m[3] = 0.0f;
    m[4] = F::mul(sy, t28);
    m[5] = F::mul(sy, t23);
    m[6] = flipped(F::mul(cpsy, SR));
    m[7] = 0.0f;
    m[8] = flipped(F::mul(sz, t30));
    m[9] = F::mul(sz, t44);
    m[10] = t24;
    m[11] = 0.0f;
    // x
    float t = F::nmsub(t6, p[0], loc[0]);
    t = F::madd(F::mul(F::mul(crcy, sz), p[2]), SP, t);
    t = F::nmsub(F::mul(F::mul(F::mul(CY, sy), p[1]), SP), SR, t);
    t = F::madd(F::mul(F::mul(CR, sy), p[1]), SY, t);
    m[12] = F::madd(F::mul(F::mul(sz, p[2]), SR), SY, t);
    // y
    t = F::mul(F::mul(F::mul(CY, sz), p[2]), SR);
    t = F::madd(F::mul(crcy, sy), p[1], t);
    t = F::madd(F::mul(cpsx, p[0]), SY, t);
    t = F::nmsub(F::mul(F::mul(F::mul(CR, sz), p[2]), SP), SY, t);
    t = F::madd(F::mul(F::mul(F::mul(sy, p[1]), SP), SR), SY, t);
    m[13] = less(loc[1], t);
    // z
    t = F::mul(F::mul(sx, p[0]), SP);
    t = F::madd(t24, p[2], t);
    t = F::nmsub(F::mul(cpsy, p[1]), SR, t);
    m[14] = less(loc[2], t);
    m[15] = one;
}

// What the matrix is made of, as it was when the update began.
struct Place {
    uint32_t w[13];         // big-endian: location, rotation, scale, scale3D, pre-pivot
    bool made = false;

    template <class M> void take(uint32_t actor) { M::rd(actor + kActorLocation, w, sizeof w); }
    uint32_t word(int i) const { return __builtin_bswap32(w[i]); }
    float num(int i) const
    {
        const uint32_t v = word(i);
        float f;
        memcpy(&f, &v, 4);
        return f;
    }
    template <class M> void make(uint32_t at)
    {
        if (made) return;
        made = true;
        const uint32_t table = 0x019AD65C;
        const uint32_t pitch = word(3), yaw = word(4), roll = word(5);
        const float SP = d3_rf<M>(table + (pitch & 0xFFFC)), SY = d3_rf<M>(table + (yaw & 0xFFFC)), SR = d3_rf<M>(table + (roll & 0xFFFC));
        const float CP = d3_rf<M>(table + ((pitch + 0x4000) & 0xFFFC)), CY = d3_rf<M>(table + ((yaw + 0x4000) & 0xFFFC)),
                    CR = d3_rf<M>(table + ((roll + 0x4000) & 0xFFFC));
        const float loc[3] = { num(0), num(1), num(2) }, s3[3] = { num(7), num(8), num(9) }, p[3] = { num(10), num(11), num(12) };
        const float one = d3_rf<M>(0x000E7120);
        float m[16];
        matrix<Quick>(m, loc, num(6), s3, p, SP, SY, SR, CP, CY, CR, one);
        V4 r0, r1, r2, r3;
        memcpy(&r0, m, 16);
        memcpy(&r1, m + 4, 16);
        memcpy(&r2, m + 8, 16);
        memcpy(&r3, m + 12, 16);
        const V4u nan = (V4u)(r0 != r0) | (V4u)(r1 != r1) | (V4u)(r2 != r2) | (V4u)(r3 != r3);
        if (__builtin_expect(v4_bits(nan), 0)) matrix<Exact>(m, loc, num(6), s3, p, SP, SY, SR, CP, CY, CR, one);
        for (int i = 0; i < 4; i++) {
            V4 v;
            memcpy(&v, m + 4 * i, 16);
            v4_st<M>(at + 16 * i, v);
        }
    }
};

// The saved registers as the lifted code has them during its calls. The octree's nodes keep some bytes of a frame that
// nobody wrote, where a called function had put r29: with these the bytes are the same too. Put back at the end.
struct Saved {
    ppu_context* ctx;
    uint64_t r[8];
    explicit Saved(ppu_context* c) : ctx(c) { memcpy(r, &c->gpr[24], sizeof r); }
    ~Saved() { memcpy(&ctx->gpr[24], r, sizeof r); }
};

// A virtual call with nothing but `this` (and r4, set before) that may be the empty function.
template <class M> static inline void vcall(ppu_context* ctx, uint32_t obj, uint32_t slot)
{
    const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
    ctx->gpr[3] = obj;
    d3_icall<M>(ctx, code);
}

// Is this object of the class whose StaticClass() is kept at 01990DD4 (UPrimitiveComponent)? The class is made on the
// first use, as in the original.
template <class M> static inline bool is_primitive(ppu_context* ctx, uint32_t obj)
{
    uint32_t cls = M::r32(kPrimitiveComponentClass);
    if (__builtin_expect(!cls, 0)) {
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 00166098);
        M::w32(kPrimitiveComponentClass, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 00165FEC);
        cls = M::r32(kPrimitiveComponentClass);
        if (!cls) return true;
    }
    for (uint32_t c = M::r32(obj + kCompClass); c; c = M::r32(c + 0x40))
        if (c == cls) return true;
    return false;
}

// 002CDA80 ConditionalAttach(component, scene, owner, matrix), its frame already taken from r1.
template <class M> static void attach_body(ppu_context* ctx, uint32_t comp, uint32_t scene, uint32_t owner, uint32_t mat)
{
    uint32_t f = M::r32(comp + kCompFlags);
    if (f & kAttached) {
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 002CD91C);
        f = M::r32(comp + kCompFlags);
    }
    M::w32(comp + kCompScene, scene);
    M::w32(comp + kCompOwner, owner);
    M::w32(comp + kCompFlags, f & ~(kNeedsReattach | kNeedsTransform));
    ctx->gpr[4] = mat;
    vcall<M>(ctx, comp, kSlotSetParentToWorld);
    vcall<M>(ctx, comp, kSlotIsValid);
    if ((uint32_t)ctx->gpr[3]) vcall<M>(ctx, comp, kSlotAttach);
    if (comp && is_primitive<M>(ctx, comp)) {
        const uint32_t streaming = M::r32(0x01A15CF0);
        ctx->gpr[4] = comp;
        vcall<M>(ctx, streaming, 0x58);
    }
}
template <class M> static inline void attach(ppu_context* ctx, uint32_t comp, uint32_t scene, uint32_t owner, uint32_t mat)
{
    const Saved keep(ctx);
    ctx->gpr[1] -= 0x90;
    ctx->gpr[28] = scene;
    ctx->gpr[29] = owner;
    ctx->gpr[30] = mat;
    ctx->gpr[31] = comp;
    attach_body<M>(ctx, comp, scene, owner, mat);
    ctx->gpr[1] += 0x90;
}

// The two things an attached component can need. `f` is its flags.
template <class M> static inline void reattach(ppu_context* ctx, uint32_t comp, uint32_t scene, uint32_t owner, uint32_t mat)
{
    ctx->gpr[4] = 1;
    vcall<M>(ctx, comp, kSlotDetach);
    M::w32(comp + kCompScene, 0);
    M::w32(comp + kCompOwner, 0);
    attach<M>(ctx, comp, scene, owner, mat);
}
template <class M> static inline void move(ppu_context* ctx, uint32_t comp, uint32_t f, uint32_t mat)
{
    M::w32(comp + kCompFlags, f & ~kNeedsTransform);
    ctx->gpr[4] = mat;
    vcall<M>(ctx, comp, kSlotSetParentToWorld);
    if (M::r32(comp + kCompFlags) & kAttached) vcall<M>(ctx, comp, kSlotUpdateTransform);
}

// 002E3748 AActor::UpdateComponentsInternal(actor, collision only).
template <class M> static inline void update_components(ppu_context* ctx, uint32_t actor, uint32_t collision)
{
    if (!collision && (int32_t)M::r32(actor + kActorComponents + 4) <= 0) return;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t mat = (uint32_t)sp - 0x1B0 + 0x70;
    ctx->gpr[1] = sp - 0x1B0;
    Place place;
    bool taken = false;
    const Saved keep(ctx);
    ctx->gpr[25] = 0;
    ctx->gpr[28] = actor;
    ctx->gpr[31] = mat;
    if (collision) {
        ctx->gpr[24] = 0x01634960;
        for (uint32_t i = 0; i < M::r32(actor + kActorComponents + 4); i++) {
            const uint32_t comp = M::r32(M::r32(actor + kActorComponents) + i * 4);
            if (!comp) continue;
            if (!taken) {
                taken = true;
                place.take<M>(actor);
            }
            ctx->gpr[26] = i * 4;
            ctx->gpr[29] = comp;
            ctx->gpr[30] = i;
            if (!is_primitive<M>(ctx, comp)) continue;
            const uint32_t f = M::r32(comp + kCompFlags);
            if (!(f & kAttached)) continue;
            if (comp != M::r32(actor + kActorCollision) && !(M::r32(comp + kCompAlwaysCollide) & 0x08000000u)) continue;
            if (!(f & (kNeedsReattach | kNeedsTransform))) continue;
            place.make<M>(mat);
            ctx->gpr[27] = M::r32(M::r32(kGWorld) + 0x40);
            if (f & kNeedsReattach) reattach<M>(ctx, comp, (uint32_t)ctx->gpr[27], actor, mat);
            else move<M>(ctx, comp, f, mat);
        }
    } else {
        for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(actor + kActorComponents + 4); i++) {
            const uint32_t comp = M::r32(M::r32(actor + kActorComponents) + i * 4);
            if (!comp) continue;
            const uint32_t f = M::r32(comp + kCompFlags);
            if (__builtin_expect(!(f & kAttached) || (f & (kNeedsReattach | kNeedsTransform)), 0)) {
                if (!taken) {
                    taken = true;
                    place.take<M>(actor);
                }
                place.make<M>(mat);
                const uint32_t scene = M::r32(M::r32(kGWorld) + 0x40);
                ctx->gpr[26] = i * 4;
                ctx->gpr[27] = comp;
                ctx->gpr[29] = i;
                ctx->gpr[30] = scene;
                if (!(f & kAttached)) attach<M>(ctx, comp, scene, actor, mat);
                else if (f & kNeedsReattach) reattach<M>(ctx, comp, scene, actor, mat);
                else move<M>(ctx, comp, f, mat);
            }
            const uint32_t code = M::r32(M::r32(M::r32(comp) + kSlotUpdateChildren));
            if (code == kNothing) continue;
            if (!taken) {                   // what it calls could move the actor
                taken = true;
                place.take<M>(actor);
            }
            ctx->gpr[26] = i * 4;
            ctx->gpr[27] = comp;
            ctx->gpr[29] = i;
            ctx->gpr[30] = M::r32(M::r32(kGWorld) + 0x40);
            ctx->gpr[3] = comp;
            d3_icall<M>(ctx, code);
        }
    }
    ctx->gpr[1] = sp;
}

// 0026D1D8: nothing for an actor that is going away.
template <class M> static inline bool actor_is_live(uint32_t actor)
{
    if (M::r32(actor + kActorFlags) & 0x08000000u) return false;
    const uint64_t f = M::r64(actor + 8);
    return !(f & 0x2000000000000000ull) && !(f & 0x600u);
}

// Fetches what the update of the actors after this one will read (the original's dcbt; the lifted code has none): the
// fourth one's own lines, the second one's list of components, the next one's first components. Only hints: nothing is
// read that an update of these actors would not read.
template <class M> static inline void fetch_ahead(uint32_t list, int32_t i, int32_t n)
{
    if constexpr (!M::overlay) {
        if (i + 4 < n) {
            const uint32_t a = M::r32(list + (uint32_t)(i + 4) * 4);
            __builtin_prefetch(M::at(a));
            __builtin_prefetch(M::at(a + 0x40));
            __builtin_prefetch(M::at(a + 0x80));
        }
        if (i + 2 < n) {
            const uint32_t a = M::r32(list + (uint32_t)(i + 2) * 4);
            if (a) __builtin_prefetch(M::at(M::r32(a + kActorComponents)));
        }
        if (i + 1 < n) {
            const uint32_t a = M::r32(list + (uint32_t)(i + 1) * 4);
            if (a) {
                const int32_t k = (int32_t)M::r32(a + kActorComponents + 4);
                const uint32_t comps = M::r32(a + kActorComponents);
                for (int32_t j = 0; j < k && j < 3; j++) {
                    const uint32_t c = M::r32(comps + (uint32_t)j * 4);
                    __builtin_prefetch(M::at(c));
                    __builtin_prefetch(M::at(c + 0x40));
                }
            }
        }
    }
}

}  // namespace d3ac
