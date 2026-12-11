// D3FN 00784070 ParticleComponentTick ret=r3 unused=f1,v2 depth=2
// UParticleSystemComponent::Tick(DeltaTime): decides whether the system is to be ticked at all (off, out of sight, the
// wrong detail level), moves it with its owner, ticks its emitters, and asks whether it has ended. Written into it: the
// emitters' tick and what it calls (emitter_tick.h), HasCompleted (0077FABC), the emitter's box (00725A64), and the
// matrix of the owner's transform.
// A virtual slot, so r3 is what the original leaves: the flag or word it last tested, or what the last call gives back.
// f1 and v2 stay unused=: the velocity's z, the original's f1 after it stores the velocity, is handed into 00750B20 and
// 0135A0E4 as there, but at the end f1 and v2 are scratch of the owner's matrix and the emitters' tick (owner_matrix.h,
// emitter_tick.h).
#include "d3/emitter_tick.h"
#include "d3/owner_matrix.h"
#include <initializer_list>

namespace {
using d3em::bit;
using d3em::slot_code;

enum : uint32_t {
    kEngine = 0x0199B880,           // a pointer
    kTickTime = 0x00784040,         // floats: 0, 1
    kDetail = 0x01A12D8C,
    kPending = 0x01A24DC0,          // a set of components
};

// A result that is no number, as the PPC makes it: the first operand that is none, else the positive default (x86's is
// negative). It happens: with a time step of 0 the velocity of a component that stands still is 0 * infinity.
inline float ppc_nan(float a, float b)
{
    uint32_t u = 0x7FC00000;
    if (a != a) memcpy(&u, &a, 4);
    else if (b != b) memcpy(&u, &b, 4);
    u |= 0x00400000;
    float r;
    memcpy(&r, &u, 4);
    return r;
}
inline float add(float a, float b) { const float r = a + b; return __builtin_expect(r != r, 0) ? ppc_nan(a, b) : r; }
inline float sub(float a, float b) { const float r = a - b; return __builtin_expect(r != r, 0) ? ppc_nan(a, b) : r; }
inline float mul(float a, float b) { const float r = a * b; return __builtin_expect(r != r, 0) ? ppc_nan(a, b) : r; }
// TArray::Empty for { data, count, max } at `at`: nothing to destroy.
template <class M> inline void empty_array(ppu_context* ctx, uint32_t at)
{
    const uint32_t max = M::r32(at + 8);
    M::w32(at + 4, 0);
    if (!max) {
        ctx->gpr[3] = 0;            // r3: the word tested, as the original leaves it
        return;
    }
    const uint32_t data = M::r32(at);
    M::w32(at + 8, 0);
    if (!data) {
        ctx->gpr[3] = 0;
        return;
    }
    ctx->gpr[3] = data;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 8;
    D3_CALL(M, ctx, 0001028C);
    M::w32(at, (uint32_t)ctx->gpr[3]);
}

// 0077FABC, with r1 as at its entry: have all emitters ended? Those that have are taken out.
template <class M> inline uint32_t has_completed(ppu_context* ctx, uint32_t comp)
{
    if (M::r8(comp + 0x269)) return 0;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    uint32_t done = 1;
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
        const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
        if (!inst) continue;
        const uint32_t lod = M::r32(inst + kInstLod);
        if (!lod) continue;
        if (!bit(M::r32(lod + 0x40), 31)) {
            if (!M::r32(M::r32(lod + 0x44) + 0x5C) && !bit(M::r32(comp + 0x224), 28)) done = 0;
        } else if ((int32_t)M::r32(M::r32(lod + 0x44) + 0x5C) > 0) {
            const uint32_t flags = M::r32(comp + 0x224);
            if (bit(flags, 28) && bit(flags, 29)) {
                if (M::r32(inst + kInstCount)) done = 0;
                continue;
            }
            uint32_t code = slot_code<M>(M::r32(inst), 0x80);
            ctx->gpr[3] = inst;
            d3_icall<M>(ctx, code);
            if (!(uint32_t)ctx->gpr[3]) {
                done = 0;
                continue;
            }
            code = slot_code<M>(M::r32(inst), 0x98);
            ctx->gpr[3] = inst;
            d3_icall<M>(ctx, code);
            code = slot_code<M>(M::r32(inst), 4);
            ctx->gpr[3] = inst;
            d3_icall<M>(ctx, code);
            M::w32(M::r32(comp + 0x1E8) + i * 4, 0);
        } else if (!bit(M::r32(comp + 0x224), 28) || M::r32(inst + kInstCount)) done = 0;
    }
    ctx->gpr[1] = sp;
    return done;
}

// The set of components gets this one: 0135A0E4(result, set, { component, 1 }, 0)
template <class M> inline void add_pending(ppu_context* ctx, uint32_t comp, uint32_t result, uint32_t pair)
{
    M::w32(pair, comp);
    M::w32(pair + 4, 1);
    ctx->gpr[3] = result;
    ctx->gpr[4] = kPending;
    ctx->gpr[5] = pair;
    ctx->gpr[6] = 0;
    D3_CALL(M, ctx, 0135A0E4);
}
}  // namespace

template <class M> void d3_ParticleComponentTick(ppu_context* ctx)
{
    const uint32_t comp = (uint32_t)ctx->gpr[3];
    uint32_t flags = M::r32(comp + 0x224);
    uint32_t tmpl = M::r32(comp + 0x1D8);
    const uint32_t emitters = M::r32(comp + 0x1EC);
    if (!bit(flags, 24) && !bit(flags, 31)) {
        ctx->gpr[3] = 0;
        return;
    }
    if (!tmpl || !emitters || !M::r32(tmpl + 0x58)) {
        ctx->gpr[3] = !tmpl || !emitters ? (bit(flags, 24) ? emitters : 1) : 0;
        return;
    }
    const uint64_t entry = ctx->gpr[1];
    const uint64_t sp = entry - 0x2C0;
    const uint32_t frame = (uint32_t)sp;
    const double given = ctx->fpr[1];
    struct Back {                       // r1 goes back however this ends
        ppu_context* c;
        uint64_t sp;
        ~Back() { c->gpr[1] = sp; }
    } back = { ctx, entry };
    ctx->gpr[1] = sp;
    if (!bit(flags, 26)) {
        // 00656C9C: does the world (of the engine's first player) stand still?
        const uint32_t world = M::r32(M::r32(M::r32(M::r32(kEngine) + 0x50) + 0x3C));
        if (M::r8(world + 0x408) == 1) {
            ctx->gpr[3] = 1;
            return;
        }
    }
    if ((int32_t)M::r8(comp + 0x122) > (int32_t)M::r32(kDetail)) {
        if (!bit(flags, 24)) {
            ctx->gpr[3] = 0;
            return;
        }
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 0074E6A0);
        if (M::r32(0x019BD6BC) || !comp) {
            ctx->gpr[3] = M::r32(0x019BD6BC);
            return;
        }
        return add_pending<M>(ctx, comp, frame + 0xB8, frame + 0xC4);
    }
    uint32_t next = flags;
    if (!bit(flags, 22)) {
        const float zero = d3_rf<M>(kTickTime);
        float hide = d3_rf<M>(comp + 0x258);
        const float of_template = d3_rf<M>(tmpl + 0xAC);
        hide = hide - of_template >= 0.0f ? hide : of_template;
        if (!(hide <= zero) && !(d3_rf<M>(comp + 0x264) <= hide) && M::r32(0x019BD6DC)) {
            ctx->gpr[3] = M::r32(kEngine);
            D3_CALL(M, ctx, 00645260);
            const double now = ctx->fpr[1];
            const float until = d3_rf<M>(comp + 0x1D0) + hide;
            flags = next = M::r32(comp + 0x224);
            tmpl = M::r32(comp + 0x1D8);
            if (!(now <= (double)until)) {            // not seen for too long
                M::w32(comp + 0x224, flags | 0x8000);
                for (uint32_t at : { 0x290u, 0x29Cu, 0x2A8u, 0x2B4u, 0x2C0u }) empty_array<M>(ctx, comp + at);
                return;
            }
        }
        const float since = (float)((double)d3_rf<M>(comp + 0x28C) + given);
        const uint32_t lods = M::r32(0x019BD6DC);
        d3_wf<M>(comp + 0x28C, since);
        if (lods == 1 && M::r32(0x0199BEA8) == 1) {
            if (!(since <= d3_rf<M>(tmpl + 0x74))) {
                M::w32(comp + 0x28C, 0);
                bool choose = false;
                if (bit(flags, 20)) choose = M::r8(comp + 0x268) == 0;
                else if (tmpl) choose = M::r8(tmpl + 0x3F) == 0;
                if (choose) {
                    const uint32_t at = frame + 0xCC;
                    const float x = d3_rf<M>(comp + 0xC0), y = d3_rf<M>(comp + 0xC4), z = d3_rf<M>(comp + 0xC8);
                    const uint32_t vtable = M::r32(comp);
                    d3_wf<M>(at, x);
                    d3_wf<M>(at + 4, y);
                    d3_wf<M>(at + 8, z);
                    const uint32_t code = slot_code<M>(vtable, 0x2C0);
                    ctx->gpr[3] = comp;
                    ctx->gpr[4] = at;
                    d3_icall<M>(ctx, code);
                    ctx->gpr[4] = ctx->gpr[3];
                    ctx->gpr[3] = comp;
                    D3_CALL(M, ctx, 0074E7D8);
                    next = M::r32(comp + 0x224);
                }
            }
        } else if (bit(flags, 11)) {
            const uint32_t code = slot_code<M>(M::r32(comp), 0x2E4);
            ctx->gpr[3] = comp;
            d3_icall<M>(ctx, code);
            next = M::r32(comp + 0x224) & ~0x800u;
        }
    }
    flags = next & ~0x8000u;
    M::w32(comp + 0x224, flags);
    const uint32_t owner = M::r32(comp + 0x4C);
    const float one = d3_rf<M>(kTickTime + 4);
    const float rate = d3_rf<M>(comp + 0x2D0) * (owner ? d3_rf<M>(owner + 0x8C) : one);
    float dt = (float)((double)rate * given);
    if (dt != dt) dt = ppc_nan(rate, (float)given);
    d3_wf<M>(comp + 0x264, add(d3_rf<M>(comp + 0x264), dt));
    if (bit(flags, 17) && owner) {
        const uint32_t attach = M::r32(comp + 0x50);
        if (bit(attach, 29) || bit(attach, 28)) {
            const uint32_t n = M::r32(owner + 0x40), list = M::r32(owner + 0x3C);
            uint32_t p = list;
            const uint32_t end = list + n * 4;
            while (p < end && M::r32(p) != comp) p += 4;
            if (p < end && (int32_t)(p - list) / 4 != -1) {
                d3em::owner_matrix<M>(owner, frame + 0x70, kTickTime + 4);
                ctx->gpr[4] = M::r32(comp + 0x48);
                ctx->gpr[3] = comp;
                ctx->gpr[5] = owner;
                ctx->gpr[6] = frame + 0x70;
                ctx->gpr[7] = 0;
                D3_CALL(M, ctx, 002CE03C);
            } else if (M::r32(M::r32(kEngine) + 0x150) != 1) {
                ctx->gpr[3] = owner;
                ctx->gpr[4] = 0;
                D3_CALL(M, ctx, 0026D1D8);
            }
        }
    }
    tmpl = M::r32(comp + 0x1D8);
    if (bit(M::r32(tmpl + 0x64), 30)) {
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 007836E0);
        tmpl = M::r32(comp + 0x1D8);
    }
    if (M::r8(tmpl + 0x3C) == 1) dt = d3_rf<M>(tmpl + 0x48);
    for (uint32_t at : { 0x290u, 0x29Cu, 0x2A8u, 0x2C0u }) empty_array<M>(ctx, comp + at);

    // the emitters that take part: an instance with a template, whose level of detail is on
    auto takes_part = [](uint32_t inst) {
        if (!inst || !M::r32(inst + kInstTemplate)) return false;
        const uint32_t lod = M::r32(inst + kInstLod);
        return lod && bit(M::r32(lod + 0x40), 31);
    };
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
        const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
        if (!takes_part(inst)) continue;
        const uint32_t vtable = M::r32(inst);
        const uint64_t suppress = bit(M::r32(comp + 0x224), 29);
        const uint32_t code = slot_code<M>(vtable, 0x20);
        if (code == 0x00724A50) d3em::emitter_tick<M>(ctx, inst, (double)dt, suppress);
        else {
            ctx->gpr[3] = inst;
            ctx->gpr[5] = suppress;
            ctx->fpr[1] = dt;
            d3_icall<M>(ctx, code);
        }
    }
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
        const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
        if (!takes_part(inst)) continue;
        const uint32_t vtable = M::r32(inst);
        const uint64_t suppress = bit(M::r32(comp + 0x224), 29);
        const uint32_t code = slot_code<M>(vtable, 0xC4);
        if (code == 0x0072960C && (int32_t)M::r32(M::r32(inst + kInstLod) + 0x94) <= 0) continue;        // no event modules
        ctx->gpr[3] = inst;
        ctx->gpr[5] = suppress;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
    }
    empty_array<M>(ctx, comp + 0x2B4);
    M::w32(comp + 0x224, M::r32(comp + 0x224) & ~0x02000000u);
    const uint32_t done = has_completed<M>(ctx, comp);
    if (done && !bit(M::r32(comp + 0x224), 30)) {
        uint32_t vtable = M::r32(comp);
        if (M::r64(comp + 0x2DC)) {                       // OnSystemFinished
            const uint32_t target = M::r32(comp + 0x2D8), of = target ? target : comp;
            bool tell = false;
            if (of) {
                const uint32_t code = slot_code<M>(target ? M::r32(target) : vtable, 0x30);
                ctx->gpr[3] = of;
                d3_icall<M>(ctx, code);
                tell = (uint32_t)ctx->gpr[3] == 0;
            }
            if (tell) {
                const uint32_t name = M::r32(0x01A16664);
                M::w32(frame + 0xB4, comp);
                vtable = M::r32(comp);
                const uint32_t number = M::r32(0x01A16668);
                const uint32_t code = slot_code<M>(vtable, 0x104);
                ctx->gpr[3] = comp;
                ctx->gpr[4] = (uint64_t)name << 32 | number;
                ctx->gpr[5] = comp + 0x2D8;
                ctx->gpr[6] = frame + 0xB4;
                ctx->gpr[7] = 0;
                d3_icall<M>(ctx, code);
            }
        }
        if (bit(M::r32(comp + 0x224), 21)) {
            ctx->gpr[3] = comp;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 002CD778);
            const uint32_t code = slot_code<M>(M::r32(comp), 0x254);
            ctx->gpr[3] = comp;
            ctx->gpr[4] = 1;
            d3_icall<M>(ctx, code);
        } else {
            ctx->gpr[3] = comp;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 0074F530);
        }
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 0074E6A0);
    }
    flags = (M::r32(comp + 0x224) & ~0x40000000u) | (done & 1) << 30;
    M::w32(comp + 0x224, flags);
    if (!bit(flags, 22) && !done && !bit(M::r32(M::r32(comp + 0x1D8) + 0x64), 28)) {
        // the emitters' boxes together; where they leave the component's bounds, or after a while, these are made anew
        float box[6] = { 0, 0, 0, 0, 0, 0 };
        bool valid = false;
        for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
            const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
            if (!takes_part(inst)) continue;
            const uint32_t code = slot_code<M>(M::r32(inst), 0x44);
            uint32_t from = inst + kInstBox;
            if (code != 0x00725A64) {
                from = frame + 0x19C;
                ctx->gpr[3] = from;
                ctx->gpr[4] = inst;
                d3_icall<M>(ctx, code);
            }
            if (!M::r8(from + 24)) continue;
            float b[6];
            for (int k = 0; k < 6; k++) b[k] = d3_rf<M>(from + 4 * k);
            if (!valid) {
                for (int k = 0; k < 6; k++) box[k] = b[k];
                valid = true;
            } else {
                for (int k = 0; k < 3; k++) box[k] = box[k] - b[k] >= 0.0f ? b[k] : box[k];
                for (int k = 3; k < 6; k++) box[k] = box[k] - b[k] >= 0.0f ? box[k] : b[k];
            }
        }
        const float since = add(d3_rf<M>(comp + 0x25C), dt);
        d3_wf<M>(comp + 0x25C, since);
        float lo[3], hi[3];
        for (int k = 0; k < 3; k++) {
            const float o = d3_rf<M>(comp + 0x5C + 4 * k), e = d3_rf<M>(comp + 0x68 + 4 * k);
            lo[k] = o - e;
            hi[k] = o + e;
        }
        bool renew = false;
        for (int k = 0; k < 6 && !renew; k++) renew = box[k] <= lo[k % 3] || box[k] >= hi[k % 3];
        if (renew || !(since <= d3_rf<M>(comp + 0x260))) {
            ctx->gpr[3] = comp;
            D3_CALL(M, ctx, 002CDC50);
            M::w32(comp + 0x25C, 0);
        }
    }
    float per = one / dt;
    if (per != per) per = ppc_nan(one, dt);
    float now[3], was[3];
    for (int k = 0; k < 3; k++) now[k] = d3_rf<M>(comp + 0xC0 + 4 * k);
    for (int k = 0; k < 3; k++) was[k] = d3_rf<M>(comp + 0x234 + 4 * k);
    for (int k = 0; k < 3; k++) d3_wf<M>(comp + 0x234 + 4 * k, now[k]);
    flags = M::r32(comp + 0x224);
    for (int k = 0; k < 3; k++) d3_wf<M>(comp + 0x240 + 4 * k, mul(sub(now[k], was[k]), per));
    ctx->fpr[1] = (double)d3_rf<M>(comp + 0x248);   // the original's f1 from here: the velocity's z, which 00750B20 and 0135A0E4 get
    if (bit(flags, 13)) {
        ctx->gpr[3] = comp;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 00750B20);
        flags = M::r32(comp + 0x224);
    }
    if (bit(flags, 19) || M::r32(0x019BD6BC) || !comp) {
        ctx->gpr[3] = bit(flags, 19) ? 1 : M::r32(0x019BD6BC);
        return;
    }
    add_pending<M>(ctx, comp, frame + 0xB0, frame + 0xBC);
}
template void d3_ParticleComponentTick<MemDirect>(ppu_context*);
template void d3_ParticleComponentTick<MemOverlay>(ppu_context*);
