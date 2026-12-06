// One pawn's frame: timers, status, effects. 0095A838 (gauges_tick): a pawn's gauges over time (health and spirit that
// come back or run down).
#pragma once
#include "d3/util_counter.h"
#include "d3/pawn.h"

namespace d3pawn {

// The entry of the status table of the pawn's kind (180 bytes each), as 0091BBC8 finds it. r1 as the caller has it.
template <class M> inline uint32_t status_entry(ppu_context* ctx, uint32_t p)
{
    const uint32_t ctl = M::r32(p + 0x460);
    if (!ctl) return 0;
    const uint64_t sp = ctx->gpr[1];
    uint32_t own;
    const uint32_t d78 = slot<M>(p, 0xD78);
    if (d78 == 0x019612A8) {                                // 009981E0
        if (M::r32(p + 0x520) & 0x100) own = 0;
        else if (!(own = M::r32(p + 0x748)) && (own = M::r32(p + 0x5E8))) own = M::r32(own + 0xEC);
    } else {
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = p;
        vcall<M>(ctx, d78);
        ctx->gpr[1] = sp;
        own = (uint32_t)ctx->gpr[3];
    }
    if (own) {
        const uint32_t mode = M::r8(p + 0x5E0);
        if (player_mode(mode) || (mode - 7u < 3u && M::r8(p + 0x5E1) == 1)) {
            const uint32_t d890 = slot<M>(p, 0x890);
            uint32_t i;
            if (d890 == 0x019608D8) i = M::r32(p + 0x2A30);  // 00959CAC
            else {
                ctx->gpr[1] = sp - 0x80;
                ctx->gpr[3] = p;
                vcall<M>(ctx, d890);
                ctx->gpr[1] = sp;
                i = (uint32_t)ctx->gpr[3];
            }
            return M::r32(own + 0x164) + i * 180;
        }
    }
    return M::r32(M::r32(M::r32(p + 0x460) + 0x37C) + 0xB0) + M::r8(p + 0x454) * 180;
}

// 0098D81C: the 65 effects of a pawn are switched on or off; those that are there and not yet so get the script's event.
// r1 as the caller has it.
template <class M> inline void switch_effects(ppu_context* ctx, uint32_t p, uint32_t on, uint32_t not_all)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t first = p + 0x2288;
    const auto stretch = [&](uint32_t from, uint32_t to) {
        for (uint32_t i = from; i < to; i++) {
            const uint32_t f = M::r32(first + i * 20);
            if (!(f & 0x80000000) || (f >> 30 & 1) == on) continue;
            const uint64_t r1 = sp - 0xB0;
            ctx->gpr[1] = r1;
            const uint32_t at = (uint32_t)r1 + 0x70;
            M::w32(at, i);
            M::w32(at + 4, on ? 0x80000000u : 0);
            ctx->gpr[3] = p;
            ctx->gpr[4] = (uint64_t)M::r32(0x01A83498) << 32 | M::r32(0x01A8349C);
            ctx->gpr[5] = 0;
            D3_CALL(M, ctx, 000C8ED4);
            ctx->gpr[4] = ctx->gpr[3];
            ctx->gpr[5] = at;
            ctx->gpr[6] = 0;
            ctx->gpr[3] = p;
            vcall<M>(ctx, slot<M>(p, 0x100));
            ctx->gpr[1] = sp;
        }
    };
    if (not_all) {
        stretch(0, 16);
        stretch(21, 32);
        stretch(50, 65);
    } else stretch(0, 65);
}

// Is this timer of a counter running? (its virtual at + 0x128)
template <class M> inline bool running(ppu_context* ctx, uint32_t counter, uint32_t i)
{
    const uint32_t d = slot<M>(counter, 0x128);
    if (d == 0x01963BD8) return !(d3_rf<M>(M::r32(counter + 0x3C) + i * 4) < d3_rf<M>(kZeroF));      // 00A63E20
    ctx->gpr[3] = counter;
    ctx->gpr[4] = i;
    vcall<M>(ctx, d);
    return (uint32_t)ctx->gpr[3] != 0;
}

// A timer of a counter is set (its virtual at + 0x130)
template <class M> inline void set_timer(ppu_context* ctx, uint32_t counter, uint32_t i, double v)
{
    const uint32_t d = slot<M>(counter, 0x130);
    if (d == 0x01963BE8) {                                  // 00A63E6C
        d3_wf<M>(M::r32(counter + 0x3C) + i * 4, (float)v);
        return;
    }
    ctx->gpr[3] = counter;
    ctx->gpr[4] = i;
    ctx->fpr[1] = v;
    vcall<M>(ctx, d);
}

}  // namespace d3pawn

namespace d3pawn {

// the virtual at + 0x8F0 (the port replaces it: always through the pointer)
template <class M> inline void change_gauge(ppu_context* ctx, uint32_t p, uint32_t which, double v, double zero, uint32_t how)
{
    ctx->gpr[3] = p;
    ctx->gpr[4] = which;
    ctx->gpr[5] = how;
    ctx->gpr[7] = (uint64_t)-1;
    ctx->fpr[1] = v;
    ctx->fpr[2] = ctx->fpr[3] = ctx->fpr[4] = zero;
    vcall<M>(ctx, slot<M>(p, 0x8F0));
}

// the virtual at + 0x8D4 with 1: 0095B308 gives the gauge at + 0x7F4
template <class M> inline int32_t gauge1(ppu_context* ctx, uint32_t p)
{
    const uint32_t d = slot<M>(p, 0x8D4);
    if (d == 0x01960960) return (int32_t)M::r32(p + 0x7F4);
    ctx->gpr[3] = p;
    ctx->gpr[4] = 1;
    vcall<M>(ctx, d);
    return (int32_t)ctx->gpr[3];
}
template <class M> inline int32_t gauge1_max(ppu_context* ctx, uint32_t p)
{
    ctx->gpr[3] = p;
    ctx->gpr[4] = 1;
    vcall<M>(ctx, slot<M>(p, 0x8D8));
    return (int32_t)ctx->gpr[3];
}
template <class M> inline double rate(ppu_context* ctx, uint32_t p)
{
    ctx->gpr[3] = p;
    vcall<M>(ctx, slot<M>(p, 0x658));
    return ctx->fpr[1];
}
inline float whole(int32_t v) { return (float)(double)v; }
inline int32_t away(int32_t v) { return (int32_t)(v < 0 ? 0u - (uint32_t)v : (uint32_t)v); }      // abs, INT_MIN as it is

// the script's event with a name and a place (Sqex03 effect calls); frame: the caller's r1 - 0x110
template <class M> inline void effect_event(ppu_context* ctx, uint32_t p, uint32_t at, uint32_t effect, uint32_t of)
{
    const uint32_t a = M::r32(0x01A83220);
    M::w32(at + 0x20, 0);
    M::w32(at + 0x00, effect);
    d3_wf<M>(at + 0x04, d3_rf<M>(of + 0x54));
    d3_wf<M>(at + 0x08, d3_rf<M>(of + 0x58));
    d3_wf<M>(at + 0x0C, d3_rf<M>(of + 0x5C));
    M::w32(at + 0x10, M::r32(of + 0x60));
    M::w32(at + 0x14, M::r32(of + 0x64));
    M::w32(at + 0x18, M::r32(of + 0x68));
    M::w32(at + 0x1C, 0xFFFFFFFFu);
    ctx->gpr[3] = p;
    ctx->gpr[4] = (uint64_t)a << 32 | M::r32(0x01A83224);
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 000C8ED4);
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[3] = p;
    ctx->gpr[5] = at;
    ctx->gpr[6] = 0;
    vcall<M>(ctx, slot<M>(p, 0x100));
}

template <class M> inline void gauge_bits(uint32_t p, uint32_t clear, uint32_t set) { M::w32(p + 0x1070, (M::r32(p + 0x1070) & ~clear) | set); }

// r1 as the caller has it
template <class M> void gauges_tick(ppu_context* ctx, uint32_t p)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x110;
    const float zero = d3_rf<M>(0x00089B90);
    int32_t v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x34);
    if (!(whole(away(v)) <= zero)) {
        v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x34);
        change_gauge<M>(ctx, p, 0, whole(v) * d3_rf<M>(M::r32(p + 0x5EC) + 0x208), zero, 0);
    }
    const uint32_t mode = M::r8(p + 0x5E0);
    if (player_mode(mode)) {
        if (gauge1<M>(ctx, p) <= 0 && !(M::r32(p + 0x1070) & 0x100000)) {
            const uint32_t c = M::r32(p + 0x5D4);
            gauge_bits<M>(p, 0, 0x100000);
            set_timer<M>(ctx, c, 17, d3_rf<M>(M::r32(p + 0x2CB8) + 0x2EC));
        }
        if (M::r32(M::r32(p + 0x5EC) + 0x14C) & 0x1000000)
            set_timer<M>(ctx, M::r32(p + 0x5D4), 31, d3_rf<M>(M::r32(p + 0x2CB8) + 0x2E8));
        if (!running<M>(ctx, M::r32(p + 0x5D4), 17)) {
            uint32_t cfg = M::r32(p + 0x5EC);
            if (M::r32(p + 0x1070) & 0x100000) {
                v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x3C);
                if (!(whole(away(v)) <= zero)) {
                    const double k = rate<M>(ctx, p);
                    v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x3C);
                    float f = whole(v) * d3_rf<M>(M::r32(p + 0x5EC) + 0x210);
                    f = (float)((double)f * k);
                    change_gauge<M>(ctx, p, 1, f * d3_rf<M>(p + 0x51C), zero, 0);
                }
                const int32_t g = gauge1<M>(ctx, p);
                if (g == gauge1_max<M>(ctx, p)) gauge_bits<M>(p, 0x100000, 0);
            } else {
                uint32_t extra;
                float drain;
                if ((M::r32(p + 0x1464) & 0x20000000) && (extra = M::r32(p + 0x2CB8), drain = d3_rf<M>(extra + 0x2F4), !(drain <= d3_rf<M>(0x00089B94)))) {
                    change_gauge<M>(ctx, p, 1, drain, zero, 1);
                } else {
                    double sum = zero;
                    if (M::r8(cfg + 0x136) == 3) {
                        sum = -(double)d3_rf<M>(kind_entry<M>(p) + 0xA4);
                        cfg = M::r32(p + 0x5EC);
                    }
                    if (M::r8(cfg + 0x136) == 3) {
                        sum = d3_rf<M>(kind_entry<M>(p) + 0xA4);
                        ctx->gpr[3] = p;
                        ctx->gpr[4] = 2;
                        vcall<M>(ctx, slot<M>(p, 0x88C));
                        const double k = ctx->fpr[1];
                        if (!(k <= zero) && !(sum <= zero)) sum = (float)(k * sum);
                        change_gauge<M>(ctx, p, 1, sum, zero, 1);
                    } else {
                        v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x38);
                        if (!(whole(away(v)) <= zero)) {
                            const double k = rate<M>(ctx, p);
                            v = (int32_t)M::r32(status_entry<M>(ctx, p) + 0x38);
                            const float dt = d3_rf<M>(p + 0x51C);
                            float f = whole(v) * d3_rf<M>(M::r32(p + 0x5EC) + 0x20C);
                            f = (float)((double)f * k);
                            sum = (float)__builtin_fma((double)f, (double)dt, sum);
                            if (sum > zero) M::w32(p + 0x10E8, M::r32(p + 0x10E8) & ~0x4000000u);
                            else if (!(M::r32(p + 0x10E8) & 0x4000000)) {
                                set_timer<M>(ctx, M::r32(p + 0x5D4), 31, d3_rf<M>(M::r32(p + 0x2CB8) + 0x2E8));
                                M::w32(p + 0x10E8, M::r32(p + 0x10E8) | 0x4000000);
                            }
                            if (!running<M>(ctx, M::r32(p + 0x5D4), 31)) change_gauge<M>(ctx, p, 1, sum, zero, 0);
                        }
                    }
                }
            }
        }
    } else if (mode - 7u < 3u && M::r8(p + 0x5E1) == 2) {
        if (!(M::r32(p + 0x1070) & 0x100000)) {
            if (gauge1<M>(ctx, p) <= 0) {
                gauge_bits<M>(p, 0, 0x100000);
                const uint32_t kind = M::r32(M::r32(M::r32(p + 0x460) + 0x398) + 0xC8) + M::r8(p + 0x455) * 196;
                set_timer<M>(ctx, M::r32(p + 0x5D4), 17, whole((int32_t)M::r32(kind + 0x28)));
            }
        } else if (!running<M>(ctx, M::r32(p + 0x5D4), 17)) {
            gauge_bits<M>(p, 0x100000, 0);
            change_gauge<M>(ctx, p, 1, whole(gauge1_max<M>(ctx, p)), zero, 0);
        }
    }
    if ((M::r32(p + 0x528) & 0x10000000) && gauge1<M>(ctx, p) <= 1 && !(M::r32(p + 0x1070) & 0x100000)) {
        const uint32_t f = (uint32_t)ctx->gpr[1];
        effect_event<M>(ctx, p, f + 0x94, M::r32(M::r32(M::r32(p + 0x2B98) + 0x2CC0) + 0x268), p);
        const uint32_t o = M::r32(p + 0x2B98);
        effect_event<M>(ctx, p, f + 0x70, M::r32(M::r32(o + 0x2CC0) + 0x26C), o);
        const int32_t m = gauge1_max<M>(ctx, p);
        ctx->gpr[3] = p;
        ctx->gpr[4] = 1;
        ctx->gpr[5] = (uint64_t)(int64_t)m;
        vcall<M>(ctx, slot<M>(p, 0x8CC));
    }
    ctx->gpr[1] = sp;
}

}  // namespace d3pawn
