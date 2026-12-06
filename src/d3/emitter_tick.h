// FParticleEmitterInstance::Tick (00724A50) and the base class's steps it calls through the vtable, in one piece:
//   00724C48  Tick_EmitterTimeSetup     (slot 0x24)
//   00724F98  Tick_SpawnParticles       (slot 0x28; the spawning itself, slot 0x70, stays a call)
//   0072505C  Tick_ModulePreUpdate      (slot 0x2C)
//   007250C4  Tick_ModuleUpdate         (slot 0x30)
//   007252FC  Tick_ModulePostUpdate     (slot 0x34)
//   0072539C  Tick_ModuleFinalUpdate    (slot 0x38)
// The other steps (KillParticles, ResetParticleParameters, UpdateOrbitData, UpdateBoundingBox) have bodies of their own
// and are called at their hooks. A vtable with anything else in a slot gets the call through the pointer.
// Every field is loaded again after a call, as in the original, and the calls are made at the original's stack depths.
#pragma once
#include "d3/particle.h"
#include "d3/vec3_exact.h"

namespace d3em {

enum : uint32_t {
    kTypeDataClass = 0x0199C0B8,        // UParticleModuleTypeDataBase's class, 0 until it is made
    kZeroTime = 0x0035E6A0,             // a float, and the double at +8: 0
    kZeroSpawn = 0x0008B6F0,
};
inline uint32_t bit(uint32_t v, int n) { return v >> n & 1; }

// A call through a vtable slot, with r3 set to the object.
template <class M> inline uint32_t slot_code(uint32_t vtable, uint32_t slot) { return M::r32(M::r32(vtable + slot)); }

// The end of a module update loop's call: module->Slot(inst, payload offset, dt)
template <class M> inline void module_call(ppu_context* ctx, uint32_t module, uint32_t slot, uint32_t inst, int32_t offset, double dt)
{
    const uint32_t code = slot_code<M>(M::r32(module), slot);
    ctx->gpr[3] = module;
    ctx->gpr[4] = inst;
    ctx->gpr[5] = (uint64_t)(int64_t)offset;
    ctx->fpr[1] = dt;
    d3_icall<M>(ctx, code);
}

// Cast<UParticleModuleTypeDataBase>(object) (01354B80), r1 as the caller has it.
template <class M> inline uint32_t cast_type_data(ppu_context* ctx, uint32_t object)
{
    if (!object) return 0;
    const uint32_t cls = M::r32(kTypeDataClass);
    if (!cls) {
        ctx->gpr[3] = object;
        D3_CALL(M, ctx, 01354B80);
        return (uint32_t)ctx->gpr[3];
    }
    for (uint32_t c = M::r32(object + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) return object;
    return 0;
}

// 00724C48: the emitter's clock moves on; a loop that ends is counted and its modules told. The delay, in f1.
template <class M> inline float time_setup(ppu_context* ctx, uint32_t inst, double dt, uint32_t lod)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t comp = M::r32(inst + kInstComponent);
    const float seconds = (float)((double)d3_rf<M>(inst + 0xE0) + dt);
    uint32_t req = M::r32(lod + 0x44);
    float delay = d3_rf<M>(inst + 0x138);
    const uint32_t vtable = M::r32(inst);
    const int32_t loops = (int32_t)M::r32(inst + 0x11C);
    const float time = d3_rf<M>(inst + 0xE4), duration = d3_rf<M>(inst + 0x128);
    uint32_t loc[3], old[3];
    if (bit(M::r32(comp + 0x224), 25)) {
        for (int i = 0; i < 3; i++) old[i] = loc[i] = M::r32(comp + 0xC0 + 4 * i);
    } else {
        for (int i = 0; i < 3; i++) old[i] = M::r32(inst + 0x2C + 4 * i);
        for (int i = 0; i < 3; i++) loc[i] = M::r32(comp + 0xC0 + 4 * i);
    }
    for (int i = 0; i < 3; i++) M::w32(inst + 0x2C + 4 * i, loc[i]);
    for (int i = 0; i < 3; i++) M::w32(inst + 0xE8 + 4 * i, old[i]);
    d3_wf<M>(inst + 0xE0, seconds);
    bool ended = false;
    if (!bit(M::r32(req + 0x50), 25)) {
        const float t = (float)((double)time + dt);
        d3_wf<M>(inst + 0xE4, t);
        ended = !(t < duration) && duration > d3_rf<M>(kZeroTime);
    } else {
        d3_wf<M>(inst + 0xE4, seconds);
        const uint64_t zb = M::r64(kZeroTime + 8);
        double zero;
        memcpy(&zero, &zb, 8);
        if (!((double)duration < zero || (double)duration == zero)) {
            const float len = fabsf(duration);
            const float n = seconds / len;
            uint32_t b;
            memcpy(&b, &n, 4);
            const int32_t e = (int32_t)(b >> 23 & 0xFF) - 127;
            if (e < 0) b = 0;
            else if (e < 31) b &= ~(0x7FFFFFu >> e);
            float whole;
            memcpy(&whole, &b, 4);
            d3_wf<M>(inst + 0xE4, len * (n - whole));
            ended = !(-d3v::fma1(duration, (float)(double)(int64_t)loops, -seconds) < duration);
        }
    }
    if (ended) {
        M::w32(inst + 0x11C, (uint32_t)loops + 1);
        ctx->gpr[1] = sp - 0xB0;
        const uint32_t code = slot_code<M>(vtable, 0x5C);
        ctx->gpr[3] = inst;
        d3_icall<M>(ctx, code);
        req = M::r32(lod + 0x44);
        const int32_t now = (int32_t)M::r32(inst + 0x11C);
        uint32_t flags = M::r32(req + 0x50);
        if (!bit(flags, 25)) {
            d3_wf<M>(inst + 0xE4, d3_rf<M>(inst + 0xE4) - d3_rf<M>(inst + 0x128));
            flags = M::r32(req + 0x50);
        }
        if (bit(flags, 23) || (bit(flags, 21) && now == 1)) {
            ctx->gpr[3] = inst;
            D3_CALL(M, ctx, 00722C40);
        }
        if (bit(M::r32(inst + 0x38), 27)) {
            for (int32_t i = -3; i < (int32_t)M::r32(lod + 0x4C); i++) {
                const uint32_t m = i == -3 ? M::r32(lod + 0x44) : i == -2 ? M::r32(lod + 0x58) : i == -1 ? M::r32(lod + 0x54)
                                                                                                : M::r32(M::r32(lod + 0x48) + (uint32_t)i * 4);
                if (!m || !bit(M::r32(m + kModFlags), 21)) continue;
                const uint32_t c = slot_code<M>(M::r32(m), 0x164);
                ctx->gpr[3] = m;
                ctx->gpr[4] = inst;
                d3_icall<M>(ctx, c);
            }
        }
        ctx->gpr[1] = sp;
    }
    if (bit(M::r32(M::r32(lod + 0x44) + 0x50), 21) && (int32_t)M::r32(inst + 0x11C) > 0) delay = d3_rf<M>(kZeroTime);
    d3_wf<M>(inst + 0xE4, d3_rf<M>(inst + 0xE4) - delay);
    return delay;
}

// 00724F98: are particles to be spawned? The fraction left over, in f1.
template <class M> inline float spawn(ppu_context* ctx, uint32_t inst, double dt, uint32_t lod, bool suppress, bool first)
{
    const uint32_t vtable = M::r32(inst);
    const uint32_t halted = bit(M::r32(inst + 0x38), 28);
    bool go = !halted && !suppress;
    if (go) go = !(d3_rf<M>(inst + 0xE4) < d3_rf<M>(kZeroSpawn));
    if (go) {
        const int32_t loops = (int32_t)M::r32(M::r32(lod + 0x44) + 0x5C);
        if (loops && (int32_t)M::r32(inst + 0x11C) >= loops) {
            const float all = d3_rf<M>(inst + 0x128) * (float)(double)(int64_t)loops;
            if (!(d3_rf<M>(inst + 0xE0) < all) && !first) go = false;
        }
    }
    if (go) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        const uint32_t code = slot_code<M>(vtable, 0x70);
        ctx->gpr[3] = inst;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        d3_wf<M>(inst + 0xDC, (float)ctx->fpr[1]);
    }
    return d3_rf<M>(inst + 0xDC);
}

// 007250C4 and 0072539C's loop: the modules that are enabled and take part, each with its payload's offset.
template <class M> inline void update_modules(ppu_context* ctx, uint32_t inst, double dt, uint32_t lod, int part, uint32_t slot)
{
    const uint32_t base = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(lod + kLodUpdateModules + 4); i++) {
        const uint32_t m = M::r32(M::r32(lod + kLodUpdateModules) + i * 4);
        if (!m) continue;
        const uint32_t flags = M::r32(m + kModFlags);
        if (!bit(flags, 25) || !bit(flags, part)) continue;
        const uint32_t at = d3p_map_find<M>(inst, M::r32(M::r32(base + kLodUpdateModules) + i * 4));
        module_call<M>(ctx, m, slot, inst, at ? (int32_t)M::r32(at) : 0, dt);
    }
}

// 0072539C
template <class M> inline void final_update(ppu_context* ctx, uint32_t inst, double dt, uint32_t lod)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xB0;
    const uint32_t base = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
    update_modules<M>(ctx, inst, dt, lod, 29, 0x12C);
    const uint32_t m = M::r32(lod + 0x54);
    if (m) {
        const uint32_t flags = M::r32(m + kModFlags);
        if (bit(flags, 25) && bit(flags, 29)) {
            const uint32_t at = d3p_map_find<M>(inst, M::r32(base + 0x54));
            module_call<M>(ctx, m, 0x12C, inst, at ? (int32_t)M::r32(at) : 0, dt);
        }
    }
    ctx->gpr[1] = sp;
}

// 00724A50, with r1 as at its entry.
template <class M> inline void emitter_tick(ppu_context* ctx, uint32_t inst, double dt, uint64_t suppress)
{
    const uint64_t entry = ctx->gpr[1], sp = entry - 0xA0;
    ctx->gpr[1] = sp;
    const uint64_t first = d3_rf<M>(inst + 0xE0) > d3_rf<M>(kZeroSpawn) ? 0 : 1;
    const uint32_t lod = M::r32(inst + kInstLod);
    auto call = [&](uint32_t code) {
        ctx->gpr[3] = inst;
        ctx->gpr[5] = lod;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
    };
    uint32_t code = slot_code<M>(M::r32(inst), 0x24);
    double delay;
    if (code == 0x00724C48) delay = time_setup<M>(ctx, inst, dt, lod);
    else {
        call(code);
        delay = ctx->fpr[1];
    }
    code = slot_code<M>(M::r32(inst), 0x88);
    ctx->gpr[3] = inst;
    if (code == 0x007290E0) D3_CALL(M, ctx, 007290E0);
    else d3_icall<M>(ctx, code);
    code = slot_code<M>(M::r32(inst), 0x28);
    if (code == 0x00724F98) d3_wf<M>(inst + 0xDC, spawn<M>(ctx, inst, dt, lod, (uint32_t)suppress != 0, first != 0));
    else {
        ctx->gpr[6] = suppress;
        ctx->gpr[7] = first;
        call(code);
        d3_wf<M>(inst + 0xDC, (float)ctx->fpr[1]);
    }
    code = slot_code<M>(M::r32(inst), 0x64);
    ctx->gpr[5] = 1202;
    ctx->gpr[3] = inst;
    ctx->fpr[1] = dt;
    if (code == 0x00726540) D3_CALL(M, ctx, 00726540);
    else d3_icall<M>(ctx, code);
    M::w32(inst + 0x144, M::r32(M::r32(lod + 0x44) + 0x44));
    code = slot_code<M>(M::r32(inst), 0x2C);
    if (code == 0x0072505C) {
        const uint32_t type = M::r32(lod + 0x54);
        ctx->gpr[1] = sp - 0x80;
        const uint32_t m = cast_type_data<M>(ctx, type);
        if (m) module_call<M>(ctx, m, 0x1A0, inst, (int32_t)M::r32(inst + 0x14), dt);
        ctx->gpr[1] = sp;
    } else call(code);
    code = slot_code<M>(M::r32(inst), 0x30);
    if (code == 0x007250C4) {
        ctx->gpr[1] = sp - 0xB0;
        update_modules<M>(ctx, inst, dt, lod, 30, 0x128);
        ctx->gpr[1] = sp;
    } else call(code);
    code = slot_code<M>(M::r32(inst), 0x34);
    if (code == 0x007252FC) {
        const uint32_t type = M::r32(lod + 0x54);
        ctx->gpr[1] = sp - 0x90;
        const uint32_t m = cast_type_data<M>(ctx, type);
        if (m) {
            module_call<M>(ctx, m, 0x128, inst, (int32_t)M::r32(inst + 0x14), dt);
            module_call<M>(ctx, m, 0x1A4, inst, (int32_t)M::r32(inst + 0x14), dt);
        }
        ctx->gpr[1] = sp;
    } else call(code);
    if ((int32_t)M::r32(inst + kInstCount) > 0) {
        code = slot_code<M>(M::r32(inst), 0x68);
        ctx->gpr[3] = inst;
        ctx->fpr[1] = dt;
        if (code == 0x00726DE8) D3_CALL(M, ctx, 00726DE8);
        else d3_icall<M>(ctx, code);
        code = slot_code<M>(M::r32(inst), 0x48);
        ctx->gpr[3] = inst;
        ctx->fpr[1] = dt;
        if (code == 0x00725AB8) D3_CALL(M, ctx, 00725AB8);
        else d3_icall<M>(ctx, code);
    }
    code = slot_code<M>(M::r32(inst), 0x38);
    if (code == 0x0072539C) final_update<M>(ctx, inst, dt, lod);
    else call(code);
    const float t = (float)((double)d3_rf<M>(inst + 0xE4) + delay);
    M::w32(inst + 0x120, 1);
    d3_wf<M>(inst + 0xE4, t);
    ctx->gpr[1] = entry;
}

}  // namespace d3em
