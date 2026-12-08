// Ticking actors: the pieces of the actor loop that call each other, so that they can be one piece of C++.
//
// Layout (AActor): 0x14 state frame, 0x48/0x4C components, 0x8C custom time dilation, 0x90 physics, 0x91 remote role,
// 0x92 role, 0x95 tick group, 0x9C base, 0xA0/0xA4 timers (28 bytes each), 0xAC flags (bit 27 being deleted,
// 26 ticked), 0xB4 more flags, 0xD8 life span, 0x188 the object TickSpecial asks.
// UActorComponent: 0x50 flags (bit 31 attached, bit 30 ticks in the editor/paused), 0x54 tick group.
// UWorld: 0x44/0x48 levels, 0x13C newly spawned actors, 0x14C ticked, 0x150 tick group. ULevel: 0x2A8/0x2AC actors.
//
// sp is always the guest's r1 as it was at the entry of the original function, so that every call keeps its depth.
#pragma once
#include "d3/script_vm.h"

namespace d3act {

enum : uint32_t {
    kWorld = 0x0199B880,
    kFnNothing = 0x00018EF0, kFnActorPendingKill = 0x00F5FD34, kFnObjectPendingKill = 0x00EF9200,
    kFnActorTick = 0x003D2140, kFnPawnTick = 0x005275D4, kFnTickAuthoritative = 0x003D30B8, kFnTickSpecial = 0x003D3248,
    kFnProcessState = 0x004DA6FC, kFnProcessState2 = 0x0084D380, kFnPawnAfterComponent = 0x0099E838, kFnProcessEvent = 0x000D0160,
};

template <class M> inline void prefetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}
// What the loop will read of the actors that come next: the actor itself eight places ahead (most actors take some 100
// cycles, a load from memory takes 300), then what hangs on it. The original's dcbt did a part of this; the lifted code
// drops it. Nothing is read in the check, where each read is counted.
template <class M> inline void prefetch_actor(uint32_t a)
{
    prefetch<M>(a);
    prefetch<M>(a + 0x48);
    prefetch<M>(a + 0x8C);
    prefetch<M>(a + 0xB4);
    prefetch<M>(a + 0xD8);
}
template <class M> inline void prefetch_list(uint32_t list, int32_t i, int32_t n)
{
    if constexpr (!M::overlay) {
        if (i == 0)
            for (int32_t k = 0; k < n && k < 8; k++) prefetch_actor<M>(M::r32(list + (uint32_t)k * 4));
        if (i + 8 < n) prefetch_actor<M>(M::r32(list + (uint32_t)(i + 8) * 4));
        if (i + 4 < n)
            if (const uint32_t a = M::r32(list + (uint32_t)(i + 4) * 4)) {
                const uint32_t vt = M::r32(a), state = M::r32(a + 0x14);
                prefetch<M>(state + 0x18);
                prefetch<M>(state + 0x2C);
                prefetch<M>(M::r32(a + 0x48));
                prefetch<M>(vt + 0x108);
                prefetch<M>(vt + 0x194);
                prefetch<M>(vt + 0x1D4);
                prefetch<M>(vt + 0x384);
            }
        if (i + 2 < n)
            if (const uint32_t a = M::r32(list + (uint32_t)(i + 2) * 4)) {
                const int32_t m = (int32_t)M::r32(a + 0x4C);
                const uint32_t c = M::r32(a + 0x48);
                for (int32_t k = 0; k < m && k < 4; k++) {
                    const uint32_t o = M::r32(c + (uint32_t)k * 4);
                    prefetch<M>(o);
                    prefetch<M>(o + 0x50);
                }
            }
    }
}
template <class M> inline uint32_t slot_code(uint32_t obj, uint32_t slot) { return M::r32(M::r32(M::r32(obj) + slot)); }
template <class M> inline void vcall(ppu_context* ctx, uint64_t r1, uint32_t code)
{
    ctx->gpr[1] = r1;
    d3_icall<M>(ctx, code);
}
// Through the guest's table, unless it is one of the component ticks met most.
template <class M> inline void call_component_tick(ppu_context* ctx, uint32_t code)
{
    switch (code) {
    case 0x0054A090: D3_CALL(M, ctx, 0054A090); return;    // USkeletalMeshComponent
    case 0x00784070: D3_CALL(M, ctx, 00784070); return;    // UParticleSystemComponent
    case 0x001C5280: D3_CALL(M, ctx, 001C5280); return;    // the light environment
    }
    d3_icall<M>(ctx, code);
}
template <class M> inline bool deleted(uint32_t a, uint32_t flags) { return (flags & 0x08000000u) || (M::r32(a + 8) & 0x20000000u); }

// TArray<void*>::AddItem
template <class M> __attribute__((noinline)) void push(ppu_context* ctx, uint64_t r1, uint32_t array, uint32_t v)
{
    const uint32_t n = M::r32(array + 4), max = M::r32(array + 8);
    M::w32(array + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)max) {
        ctx->gpr[1] = r1;
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n + 1);
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        const uint32_t room = (uint32_t)ctx->gpr[3], data = M::r32(array);
        M::w32(array + 8, room);
        if (data | room) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = room << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(array, (uint32_t)ctx->gpr[3]);
        }
    }
    if (const uint32_t at = M::r32(array) + (n << 2)) M::w32(at, v);
}

// Does an object of tick group r8(at) (1 to 4: later ones) wait for a later group? Then it goes into that group's list.
template <class M> inline bool deferred(ppu_context* ctx, uint64_t r1, int32_t now, uint32_t lists, uint32_t at, uint32_t object)
{
    if (now >= 4) return false;
    const uint32_t g = M::r8(at);
    if (g - 1u >= 4u || now >= (int32_t)g) return false;
    push<M>(ctx, r1, lists + (g - 1) * 0x18, object);
    return true;
}

// 003A6990: the components of an actor, each followed by the actor's own hook (slot 0x384). `lists` may be 0.
template <class M> inline void tick_components(ppu_context* ctx, uint64_t sp, uint32_t a, double dt, uint32_t type, uint32_t lists)
{
    const uint64_t fr = sp - 0xB0;
    bool all = true;
    if (type == 1) {
        ctx->gpr[3] = a;
        vcall<M>(ctx, fr, slot_code<M>(a, 0x1E0));
        all = (uint32_t)ctx->gpr[3] != 0;
    }
    for (int32_t i = 0;; i++) {
        const int32_t n = (int32_t)M::r32(a + 0x4C);
        if (i >= n) return;
        const uint32_t at = M::r32(a + 0x48) + (uint32_t)i * 4;
        const uint32_t c = M::r32(at);
        if (c) do {
            if (!all) {
                if (!(M::r32(c + 0x50) & 0x40000000u)) break;
                ctx->gpr[1] = fr;
                ctx->gpr[3] = M::r32(kWorld);
                D3_CALL(M, ctx, 00645288);
                if ((uint32_t)ctx->gpr[3]) break;
            }
            if (lists && deferred<M>(ctx, fr, (int32_t)M::r32(M::r32(kWorld) + 0x150), lists + 0xC, c + 0x54, c)) break;
            // 002CDCD0
            if (!(M::r32(c + 0x50) & 0x80000000u)) break;
            const uint32_t code = slot_code<M>(c, 0x13C);
            if (code == kFnNothing) break;
            ctx->gpr[1] = fr - 0x70;
            ctx->gpr[3] = c;
            ctx->fpr[1] = dt;
            call_component_tick<M>(ctx, code);
        } while (0);
        const uint32_t code = slot_code<M>(a, 0x384);
        if (code == kFnNothing) continue;
        if (code == kFnPawnAfterComponent) {
            if (i >= (int32_t)M::r32(a + 0x4C) || M::r32(M::r32(a + 0x48) + (uint32_t)i * 4) != M::r32(a + 0x384)) continue;
            ctx->gpr[1] = fr - 0x70;
            ctx->gpr[3] = a;
            D3_CALL(M, ctx, 0099E1F0);
            continue;
        }
        ctx->gpr[3] = a;
        ctx->gpr[4] = (uint32_t)i;
        vcall<M>(ctx, fr, code);
    }
}

// 003D1C58 (UpdateTimers) when no timer fires or goes away: they only count on. False (and nothing written) else.
template <class M> inline bool timers_quiet(uint32_t a, double dt)
{
    const int32_t n = (int32_t)M::r32(a + 0xA4);
    if (n <= 0) return true;
    const uint32_t t = M::r32(a + 0xA0);
    const auto counted = [&](uint32_t e) { return (float)__builtin_fma(dt, (double)d3_rf<M>(e + 0x14), (double)d3_rf<M>(e + 0x10)); };
    if (slot_code<M>(a, 0x30) != kFnActorPendingKill) return false;
    if (!deleted<M>(a, M::r32(a + 0xAC))) {
        const float zero = d3_rf<M>(0x0008B6F0);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t e = t + (uint32_t)i * 28;
            const float rate = d3_rf<M>(e + 0xC);
            const uint32_t o = M::r32(e + 0x18);
            if (rate == zero || !o) return false;
            const uint32_t code = slot_code<M>(o, 0x30);
            if (code == kFnActorPendingKill) {
                if (deleted<M>(o, M::r32(o + 0xAC))) return false;
            } else if (code != kFnObjectPendingKill || (M::r32(o + 8) & 0x20000000u)) {
                return false;
            }
            if (!(rate >= (M::r32(e) & 0x40000000u ? d3_rf<M>(e + 0x10) : counted(e)))) return false;
        }
    }
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = t + (uint32_t)i * 28;
        if (!(M::r32(e) & 0x40000000u)) d3_wf<M>(e + 0x10, counted(e));
    }
    return true;
}

// An event of the actor by its FName: FindFunctionChecked and ProcessEvent
template <class M> inline void process_event(ppu_context* ctx, uint64_t r1, uint32_t a, uint32_t name_at, uint32_t parms)
{
    const uint64_t name = M::r64(name_at);
    const d3vm::Kept* kept;
    uint32_t f = d3vm::find_function<M>(a, name, kept);
    ctx->gpr[1] = r1;
    if (__builtin_expect(!f, 0)) {
        ctx->gpr[3] = a;
        ctx->gpr[4] = name;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 000C8ED4);
        f = (uint32_t)ctx->gpr[3];
    }
    const uint32_t code = slot_code<M>(a, 0x100);
    ctx->gpr[3] = a;
    ctx->gpr[4] = f;
    ctx->gpr[5] = parms;
    ctx->gpr[6] = 0;
    if (code == kFnProcessEvent) D3_CALL(M, ctx, 000D0160);
    else d3_icall<M>(ctx, code);
}

// The start of 003D30B8: the script's Tick event, the state's code, the timers.
template <class M> inline void tick_script(ppu_context* ctx, uint64_t fr, uint32_t a, double dt)
{
    const uint32_t state = M::r32(a + 0x14);
    if (!state || (M::r32(state + 0x2C) & 0x00020000u)) {       // the probe bit of Tick
        d3_wf<M>((uint32_t)fr + 0x70, (float)dt);
        process_event<M>(ctx, fr, a, 0x01A16C14, (uint32_t)fr + 0x70);
    }
    const uint32_t code = slot_code<M>(a, 0x108);
    bool idle = false;
    if (code == kFnProcessState || code == kFnProcessState2) {  // both do nothing without code to run
        const uint32_t s = M::r32(a + 0x14);
        idle = !s || !M::r32(s + 0x18);
    }
    if (!idle) {
        ctx->gpr[3] = a;
        ctx->fpr[1] = dt;
        vcall<M>(ctx, fr, code);
    }
    if (__builtin_expect(!timers_quiet<M>(a, dt), 0)) {
        ctx->gpr[1] = fr;
        ctx->gpr[3] = a;
        ctx->fpr[1] = dt;
        D3_CALL(M, ctx, 003D1C58);
    }
}

// 003D30B8: AActor::TickAuthoritative
template <class M> inline void tick_authoritative(ppu_context* ctx, uint64_t sp, uint32_t a, double dt)
{
    const uint64_t fr = sp - 0x90;
    tick_script<M>(ctx, fr, a, dt);
    const double life = d3_rf<M>(a + 0xD8);
    const uint32_t flags = M::r32(a + 0xAC), physics = M::r8(a + 0x90), role = M::r8(a + 0x92), vt = M::r32(a);
    if (!(life == (double)d3_rf<M>(0x003B9B20))) {
        const float left = (float)(life - dt);
        d3_wf<M>(a + 0xD8, left);
        if (!(left > d3_rf<M>(0x003B9B24))) {
            ctx->gpr[1] = fr;
            ctx->gpr[3] = M::r32(kWorld);
            ctx->gpr[4] = a;
            ctx->gpr[5] = 0;
            ctx->gpr[6] = 1;
            D3_CALL(M, ctx, 003D2948);
            return;
        }
    }
    if ((flags & 0x08000000u) || physics == 0 || role == 2) return;
    ctx->gpr[3] = a;
    ctx->fpr[1] = dt;
    vcall<M>(ctx, fr, M::r32(M::r32(vt + 0x204)));
}

// Calls of 003D2140 that the native body leaves to the lifted one
template <class M> inline bool tick_is_rare(uint32_t a, uint32_t type) { return type == 1 || M::r8(a + 0x91) == 2; }

// 003D2140: AActor::Tick. Always returns 1.
template <class M> inline void actor_tick(ppu_context* ctx, uint64_t sp, uint32_t a, double dt)
{
    const uint64_t fr = sp - 0x90;
    const uint32_t flags = (M::r32(a + 0xAC) & ~0x04000000u) | (M::r32(M::r32(kWorld) + 0x14C) & 1u) << 26;
    M::w32(a + 0xAC, flags);
    const uint32_t role = M::r8(a + 0x92);
    if (role > 1) {
        const uint32_t code = slot_code<M>(a, 0x1D4);
        if (code == kFnTickAuthoritative) {
            tick_authoritative<M>(ctx, fr, a, dt);
        } else {
            ctx->gpr[3] = a;
            ctx->fpr[1] = dt;
            vcall<M>(ctx, fr, code);
        }
    } else if (role == 1) {
        ctx->gpr[3] = a;
        ctx->fpr[1] = dt;
        vcall<M>(ctx, fr, slot_code<M>(a, 0x1D8));
    } else if (!(flags & 0x08000000u)) {
        const uint32_t physics = M::r8(a + 0x90);
        if (physics == 2 || physics == 5 || physics == 6 || physics == 7) {
            ctx->gpr[3] = a;
            ctx->fpr[1] = dt;
            vcall<M>(ctx, fr, slot_code<M>(a, 0x204));
        }
    }
    if (M::r32(a + 0xAC) & 0x08000000u) return;
    const uint32_t special = slot_code<M>(a, 0x1DC);
    if (special != kFnTickSpecial || ((M::r32(a + 0xB4) & 0x00100000u) && M::r32(a + 0x188))) {
        ctx->gpr[3] = a;
        ctx->fpr[1] = dt;
        vcall<M>(ctx, fr, special);
    }
    if (__builtin_expect(!(M::r32(a + 0xB4) & 0x01000000u), 1)) return;
    process_event<M>(ctx, fr, a, 0x01A1668C, 0);
    ctx->gpr[6] = M::r32(a + 0xAC) >> 20 & 1u;
    ctx->gpr[1] = fr;
    ctx->gpr[3] = a;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 002DF67C);
    const uint32_t k = (uint32_t)fr + 0x48;
    d3_wf<M>(k, d3_rf<M>(0x00089B90));
    d3_wf<M>(k + 4, d3_rf<M>(0x00089B90));
    d3_wf<M>(k + 8, d3_rf<M>(0x00089B94));
    ctx->gpr[3] = a;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = M::r64(k);
    ctx->gpr[7] = M::r64(k + 8);
    vcall<M>(ctx, fr, slot_code<M>(a, 0x200));
    M::w32(a + 0xB4, M::r32(a + 0xB4) & ~0x01000000u);
}

// A call of slot 0x194 (Tick), AActor's and APawn's directly. The result's low 32 bits.
template <class M> inline uint32_t call_tick(ppu_context* ctx, uint64_t r1, uint32_t a, double dt, uint32_t type, uint64_t type_reg)
{
    const uint32_t code = slot_code<M>(a, 0x194);
    if (code == kFnActorTick || code == kFnPawnTick) {
        uint64_t sp = r1;
        if (code == kFnPawnTick) {                       // 005275D4: what it stands on ticks first
            sp = r1 - 0x90;
            const uint32_t base = M::r32(a + 0x9C);
            if (base && (M::r32(a + 0x200) & 0x10u)) {
                const uint32_t f = M::r32(base + 0xAC);
                if ((f >> 26 & 1u) != M::r32(M::r32(kWorld) + 0x14C) && (f & 0xC0000000u) != 0xC0000000u && !(f & 0x01000000u) &&
                    M::r8(a + 0x95) == M::r8(base + 0x95)) {
                    ctx->gpr[3] = base;
                    ctx->gpr[5] = type_reg;
                    ctx->fpr[1] = dt;
                    vcall<M>(ctx, sp, slot_code<M>(base, 0x194));
                }
            }
        }
        if (__builtin_expect(tick_is_rare<M>(a, type), 0)) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = a;
            ctx->gpr[5] = type_reg;
            ctx->fpr[1] = dt;
            D3_CALL(M, ctx, 003D2140);
            return (uint32_t)ctx->gpr[3];
        }
        actor_tick<M>(ctx, sp, a, dt);
        return 1;
    }
    ctx->gpr[3] = a;
    ctx->gpr[5] = type_reg;
    ctx->fpr[1] = dt;
    vcall<M>(ctx, r1, code);
    return (uint32_t)ctx->gpr[3];
}

// One actor of the list: later group, or Tick and its components. `fr` is the loop's own frame.
template <class M>
inline void tick_actor(ppu_context* ctx, uint64_t fr, uint32_t world, uint32_t a, double dt, uint32_t type, uint64_t type_reg, uint32_t lists)
{
    const uint32_t flags = M::r32(a + 0xAC);
    if (deleted<M>(a, flags)) return;
    if (deferred<M>(ctx, fr, (int32_t)M::r32(world + 0x150), lists, a + 0x95, a)) return;
    if ((flags >> 26 & 1u) != M::r32(world + 0x14C)) {
        const double own = (double)(float)(dt * (double)d3_rf<M>(a + 0x8C));
        if (call_tick<M>(ctx, fr, a, own, type, type_reg) != 1) return;
    }
    tick_components<M>(ctx, fr, a, dt, type, lists);
}

// The list of newly spawned actors is emptied.
template <class M> inline void empty_spawned(ppu_context* ctx, uint64_t fr, uint32_t w)
{
    if ((int32_t)M::r32(w + 0x144) >= 0) {
        M::w32(w + 0x140, 0);
        return;
    }
    const uint32_t p = M::r32(w + 0x13C);
    M::w32(w + 0x140, 0);
    M::w32(w + 0x144, 0);
    if (!p) return;
    ctx->gpr[1] = fr;
    ctx->gpr[3] = p;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 8;
    D3_CALL(M, ctx, 0001028C);
    M::w32(w + 0x13C, (uint32_t)ctx->gpr[3]);
}

// The end of both loops: the newly spawned actors
template <class M> inline void tick_spawned(ppu_context* ctx, uint64_t fr, uint32_t w, double dt, uint64_t type_reg, uint32_t lists)
{
    ctx->gpr[1] = fr;
    ctx->gpr[3] = w;
    if (M::r32(w + 0x150) == 1) {
        ctx->gpr[4] = lists;
        D3_CALL(M, ctx, 003A6D20);
        return;
    }
    ctx->gpr[5] = type_reg;
    ctx->fpr[1] = dt;
    D3_CALL(M, ctx, 003A6FF4);
}

}  // namespace d3act
